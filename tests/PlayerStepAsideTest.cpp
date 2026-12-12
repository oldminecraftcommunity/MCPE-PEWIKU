#include <doctest/doctest.h>

#include <vector>

#include "SharedConstants.h"
#include "TestWorld.h"
#include "server/ServerLevel.h"
#include "world/entity/player/Player.h"
#include "world/level/LevelSettings.h"
#include "world/level/storage/MemoryLevelStorage.h"
#include "world/level/tile/Tile.h"

namespace {

const int Centre = 128, Floor = 100;

// A square room with a stone floor and walls, high above the ground.
struct Room {
    explicit Room(int halfSize)
        : level(&storage, "room", LevelSettings(1, GameType::Creative), SharedConstants::GeneratorVersion),
          host(&level, true), guest(&level, true) {
        const int wall = halfSize + 1;
        for (int x = -wall; x <= wall; ++x)
            for (int z = -wall; z <= wall; ++z) {
                const bool isWall = x == -wall || x == wall || z == -wall || z == wall;
                for (int y = Floor - 1; y < Floor + (isWall ? 5 : 0); ++y)
                    level.setTile(Centre + x, y, Centre + z, Tile::rock->id);
            }
        place(host, 0);
        place(guest, 0);
    }

    void place(Player& player, float up) { player.moveTo(Centre + 0.5f, Floor + up, Centre + 0.5f, 0, 0); }

    void stepAside() { guest.stepAsideFrom({&host, &guest}); }

    MemoryLevelStorage storage;
    ServerLevel level;
    Player host, guest;
};

} // namespace

TEST_CASE("A new player does not appear inside another one") {
    initWorldStatics();
    Room room(2);

    SUBCASE("next to the player") {}
    SUBCASE("also when the place is in the air above") { room.place(room.guest, 2); }
    room.stepAside();

    CHECK_FALSE(room.guest.bb.intersects(room.host.bb));
    CHECK(room.level.getCubes(&room.guest, room.guest.bb).empty());
    CHECK(room.guest.bb.y0 > Floor);
    CHECK(room.guest.bb.y0 < Floor + 0.5f);
}

TEST_CASE("A new player does not step into lava or a pit") {
    initWorldStatics();
    Room room(1);
    for (int x = -1; x <= 1; ++x)
        for (int z = -1; z <= 1; ++z) {
            if (x == 0 && z == 0)
                continue;
            if (x == 1 && z == 1)
                continue;
            if (x < 0) {
                room.level.setTile(Centre + x, Floor, Centre + z, Tile::calmLava->id);
            } else {
                room.level.setTile(Centre + x, Floor - 1, Centre + z, 0);
            }
        }
    room.stepAside();

    CHECK(room.guest.x == doctest::Approx(Centre + 1.5f));
    CHECK(room.guest.z == doctest::Approx(Centre + 1.5f));
}

TEST_CASE("A new player stays when nobody is there or there is no room around") {
    initWorldStatics();

    SUBCASE("nobody") {
        Room room(2);
        room.host.moveTo(Centre + 1.5f, Floor, Centre + 0.5f, 0, 0);
        room.stepAside();
        CHECK(room.guest.x == Centre + 0.5f);
        CHECK(room.guest.z == Centre + 0.5f);
    }
    SUBCASE("no room") {
        Room room(0);
        for (int x = -3; x <= 3; ++x)
            for (int z = -3; z <= 3; ++z)
                if (x != 0 || z != 0)
                    for (int y = Floor; y < Floor + 5; ++y)
                        room.level.setTile(Centre + x, y, Centre + z, Tile::rock->id);
        room.stepAside();
        CHECK(room.guest.x == Centre + 0.5f);
        CHECK(room.guest.z == Centre + 0.5f);
    }
}
