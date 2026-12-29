#include <doctest/doctest.h>

#include "MobArena.h"
#include "world/Facing.h"
#include "world/entity/player/Player.h"
#include "world/item/Item.h"
#include "world/level/tile/Tile.h"

namespace {

constexpr int X = 128;
constexpr int Z = 128;
constexpr int OnWestWall = 1;
constexpr int OnFloor = 5;

// A corner of the floor and a wall
struct TorchWorld : public MobArena {
    TorchWorld() {
        player = addPlayer(X + 3.5f, Z + 0.5f);
        fill(X - 1, Floor, Z, X, Floor + 1, Z + 1, Tile::rock->id);
    }

    void placeAgainst(int x, int y, int z, int face) {
        ItemInstance torch(Tile::torch);
        REQUIRE(Item::items[Tile::torch->id]->useOn(&torch, player, &level, x, y, z, face, 0.5f, 0.5f, 0.5f));
        REQUIRE(level.getTile(X, Floor, Z) == Tile::torch->id);
    }

    Player* player;
};

} // namespace

TEST_CASE("A torch stays on the side it is placed against") {
    TorchWorld world;
    SUBCASE("on the floor beside a wall") {
        world.placeAgainst(X, Floor - 1, Z, Facing::UP);
        CHECK(world.level.getData(X, Floor, Z) == OnFloor);
    }
    SUBCASE("on the wall") {
        world.placeAgainst(X - 1, Floor, Z, Facing::EAST);
        CHECK(world.level.getData(X, Floor, Z) == OnWestWall);
    }
}

TEST_CASE("A torch placed without a side finds one") {
    TorchWorld world;
    world.level.setTile(X, Floor, Z, Tile::torch->id);
    CHECK(world.level.getData(X, Floor, Z) == OnWestWall);
}
