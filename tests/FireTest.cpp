#include <doctest/doctest.h>

#include "SharedConstants.h"
#include "TestWorld.h"
#include "network/RakNetInstance.h"
#include "server/ServerLevel.h"
#include "world/level/LevelSettings.h"
#include "world/level/storage/MemoryLevelStorage.h"
#include "world/level/tile/FireTile.h"

// World generation used to leave ~100 000 gravel ticks in the queue, and fire waited for them about a minute
TEST_CASE("fire spreads in a new world at once") {
    initWorldStatics();
    MemoryLevelStorage storage;
    IRakNetInstance nobody;
    ServerLevel level(&storage, "fire", LevelSettings(12345, GameType::Survival), SharedConstants::GeneratorVersion);
    level.raknetInstance = &nobody;
    generateWorld(level);

    const int y = 100;
    for (int x = 95; x <= 105; ++x)
        for (int z = 95; z <= 105; ++z)
            REQUIRE(level.setTile(x, y, z, Tile::wood->id));
    REQUIRE(level.setTile(100, y + 1, 100, Tile::fire->id));

    for (int t = 0; t < 400; ++t)
        level.tick();

    int fire = 0;
    int planks = 0;
    for (int x = 95; x <= 105; ++x)
        for (int z = 95; z <= 105; ++z) {
            fire += level.getTile(x, y + 1, z) == Tile::fire->id;
            planks += level.getTile(x, y, z) == Tile::wood->id;
        }
    CHECK(fire > 1);
    CHECK(planks < 121);
}
