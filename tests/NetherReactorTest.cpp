#include <doctest/doctest.h>

#include <set>
#include <vector>

#include "MobArena.h"
#include "world/entity/player/Player.h"
#include "world/item/Item.h"
#include "world/level/tile/NetherReactor.h"
#include "world/level/tile/NetherReactorPattern.h"
#include "world/level/tile/Tile.h"
#include "world/level/tile/entity/NetherReactorTileEntity.h"

namespace {

// Low enough for the dome
const int X = 128, Y = 60, Z = 128;
const int RunSeconds = 46;

struct Reactor : MobArena {
    Reactor() {
        NetherReactorPattern pattern;
        for (int layer = 0; layer < 3; ++layer)
            for (int x = 0; x < 3; ++x)
                for (int z = 0; z < 3; ++z)
                    level.setTile(X - 1 + x, Y - 1 + layer, Z - 1 + z, pattern.getTileAt(layer, x, z));
    }

    bool start() {
        Player* player = addPlayer(X + 3.5f, Z + 0.5f);
        player->moveTo(X + 3.5f, (float)Y, Z + 0.5f, 0, 0);
        return Tile::netherReactor->use(&level, X, Y, Z, player);
    }

    NetherReactorTileEntity* core() { return static_cast<NetherReactorTileEntity*>(level.getTileEntity(X, Y, Z)); }
};

std::set<int> reactorItems() {
    return {Item::yellowDust->id, Item::seeds_melon->id, Tile::mushroom1->id,    Tile::mushroom2->id,
            Item::reeds->id,      Tile::cactus->id,      Item::netherQuartz->id, Item::arrow->id,
            Item::bed->id,        Item::bone->id,        Item::book->id,         Item::bow->id,
            Item::bowl->id,       Item::feather->id,     Item::painting->id,     Item::door_wood->id};
}

} // namespace

TEST_CASE("A nether reactor gives only the items of its list") {
    Reactor reactor;
    REQUIRE(reactor.core() != nullptr);

    std::set<int> given;
    for (int i = 0; i < 5000; ++i)
        given.insert(reactor.core()->getSpawnItem().id);
    CHECK(given == reactorItems());
}

TEST_CASE("A nether reactor runs to its end") {
    Reactor reactor;
    REQUIRE(reactor.start());
    CHECK(reactor.level.getData(X, Y, Z) == 1);

    const std::set<int> known = reactorItems();
    int drops = 0;
    for (int i = 0; i <= RunSeconds * SharedConstants::TicksPerSecond; ++i) {
        reactor.tick(1);
        for (const ItemInstance& item : reactor.takeDrops()) {
            CHECK(known.count(item.id) == 1);
            ++drops;
        }
    }
    CHECK(drops > 0);
    CHECK(reactor.level.getData(X, Y, Z) == 2);
    CHECK(reactor.level.getTile(X + 1, Y, Z + 1) == Tile::obsidian->id);
}
