#include <doctest/doctest.h>

#include <algorithm>
#include <cmath>
#include <cstdlib>
#include <set>
#include <string>
#include <vector>

#include "MobArena.h"
#include "network/packet/SetTimePacket.h"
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
const int DayLength = Level::TICKS_PER_DAY;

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

    // In the order of the game
    void run(int ticks) {
        for (int i = 0; i < ticks; ++i) {
            level.tickEntities();
            level.tick();
        }
    }

    NetherReactorTileEntity* core() { return static_cast<NetherReactorTileEntity*>(level.getTileEntity(X, Y, Z)); }
};

class Reader : public Player
{
public:
    explicit Reader(Level* level) : Player(level, false) {}
    void displayClientMessage(const std::string& messageId) override { messages.push_back(messageId); }

    std::vector<std::string> messages;
};

// As on the computer of a guest: goes by itself and is set by the packets of the host
class GuestClock : public IRakNetInstance
{
public:
    explicit GuestClock(long time) : time(time) {}

    void tick() { ++time; }
    void send(Packet& packet) override {
        if (const auto* setTime = dynamic_cast<const SetTimePacket*>(&packet)) time = setTime->time;
    }

    long time;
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

TEST_CASE("A click on a nether reactor gives one message, from the host") {
    Reactor reactor;
    Reader* player = reactor.add(new Reader(&reactor.level), X + 3.5f, (float)Y, Z + 0.5f);
    const auto click = [&](bool isGuest) {
        reactor.level.isClientSide = isGuest;
        player->messages.clear();
        return Tile::netherReactor->use(&reactor.level, X, Y, Z, player);
    };
    std::string message;
    bool starts = false;
    SUBCASE("Built right") {
        message = "tile.netherreactor.active";
        starts = true;
    }
    SUBCASE("Built wrong") {
        message = "tile.netherreactor.wrongPattern";
        reactor.level.setTile(X + 1, Y - 1, Z + 1, Tile::dirt->id);
    }
    SUBCASE("A player is too far") {
        message = "tile.netherreactor.playersTooFar";
        reactor.addPlayer(X + 20.5f, Z + 0.5f);
    }
    CAPTURE(message);

    // The game of a guest answers the same, because after a refusal the item in the hand is used
    CHECK(click(true) == starts);
    CHECK(player->messages.empty());
    CHECK_FALSE(reactor.level.isNightMode());
    CHECK(reactor.level.getData(X, Y, Z) == 0);

    CHECK(click(false) == starts);
    CHECK(player->messages == std::vector<std::string>{message});
    reactor.tick(1);
    CHECK(static_cast<bool>(reactor.level.isNightMode()) == starts);
}

TEST_CASE("The night of a nether reactor ends with its core") {
    Reactor reactor;
    REQUIRE(reactor.start());
    reactor.run(40);
    CHECK(reactor.level.isNightMode());

    reactor.level.setTile(X, Y, Z, 0);
    CHECK_FALSE(reactor.level.isNightMode());
    const long time = reactor.level.getTime();
    reactor.run(10);
    CHECK(reactor.level.getTime() == time + 10);
}

TEST_CASE("The night of a nether reactor goes on after a restart") {
    CompoundTag saved;
    {
        Reactor reactor;
        REQUIRE(reactor.start());
        reactor.run(100);
        REQUIRE(reactor.core()->save(saved));
    }
    Reactor reactor;
    reactor.core()->load(saved);
    reactor.run(1);
    CHECK(reactor.level.isNightMode());
    reactor.run(RunSeconds * SharedConstants::TicksPerSecond - 100);
    CHECK(reactor.level.getData(X, Y, Z) == 2);
    CHECK_FALSE(reactor.level.isNightMode());
}

TEST_CASE("It is night while any nether reactor works") {
    Reactor reactor;
    reactor.level.setTime(Level::MIDDLE_OF_NIGHT_TIME);
    REQUIRE(reactor.start());
    reactor.run(100);
    const int otherX = X + 40;
    reactor.level.setTile(otherX, Y, Z, Tile::netherReactor->id);
    static_cast<NetherReactorTileEntity*>(reactor.level.getTileEntity(otherX, Y, Z))->lightItUp(otherX, Y, Z);
    reactor.run(1);

    SUBCASE("The first ends") {
        reactor.run(RunSeconds * SharedConstants::TicksPerSecond - 50);
        CHECK(reactor.level.getData(X, Y, Z) == 2);
    }
    SUBCASE("The first is broken") {
        reactor.level.setTile(X, Y, Z, 0);
        reactor.run(10);
    }
    CHECK(reactor.level.isNightMode());
    CHECK(reactor.level.getTime() == Level::MIDDLE_OF_NIGHT_TIME);
    reactor.level.setTile(otherX, Y, Z, 0);
    CHECK_FALSE(reactor.level.isNightMode());
}

TEST_CASE("The night of a nether reactor comes on the same day") {
    MobArena arena;
    arena.level.setTime(3 * DayLength + 100);
    arena.level.setNightMode(true);
    for (int i = 0; i < DayLength / 20; ++i)
        arena.level.tick();
    CHECK(arena.level.getTime() == 3 * DayLength + Level::MIDDLE_OF_NIGHT_TIME);
}

TEST_CASE("Guests have the time of the host while a nether reactor makes it night") {
    constexpr int ReactorTicks = RunSeconds * SharedConstants::TicksPerSecond;
    // In the morning at any tick, just before the middle of the night, after it
    for (const long start : {100, 107, 11993, 12500}) {
        GuestClock guest(start);
        MobArena arena;
        arena.level.setTime(start);
        arena.level.raknetInstance = &guest;
        long largest = 0;
        const auto run = [&](int ticks) {
            for (int i = 0; i < ticks; ++i) {
                guest.tick();
                arena.level.tick();
                largest = (std::max)(largest, std::labs(guest.time - arena.level.getTime()));
            }
        };
        arena.level.setNightMode(true);
        run(ReactorTicks);
        arena.level.setNightMode(false);
        run(300);
        CAPTURE(start);
        CHECK(largest <= 1);
    }
}

TEST_CASE("A late packet does not set the clock of a guest back in the night of a reactor") {
    struct Connection : IRakNetInstance {
        void send(Packet& packet) override { reliability = packet.reliability; }
        PacketReliability reliability = RELIABLE_ORDERED;
    } connection;
    MobArena arena;
    arena.level.raknetInstance = &connection;
    arena.level.setTime(255);
    arena.level.tick();
    CHECK(connection.reliability == RELIABLE);

    arena.level.setNightMode(true);
    arena.level.tick();
    CHECK(connection.reliability == UNRELIABLE_SEQUENCED);
}

TEST_CASE("The sky moves from tick to tick without jumps") {
    MobArena arena(Level::MIDDLE_OF_NIGHT_TIME - 130);
    const auto getLargestJump = [&](int ticks) {
        float largest = 0;
        for (int i = 0; i < ticks; ++i) {
            const float expected = arena.level.getTimeOfDay(1);
            arena.level.tick();
            largest = (std::max)(largest, std::fabs(arena.level.getTimeOfDay(0) - expected));
        }
        return largest * DayLength;
    };
    CHECK(getLargestJump(5) < 0.1f);
    arena.level.setNightMode(true);
    CHECK(getLargestJump(20) < 0.1f);
}
