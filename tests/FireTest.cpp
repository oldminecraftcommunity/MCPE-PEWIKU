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

    // A single fire goes out half the time, so nine are lit
    const int y = 100;
    const int first = 85, last = 115;
    const auto isLit = [](int x, int z) { return x % 10 == 0 && z % 10 == 0; };
    for (int x = first; x <= last; ++x)
        for (int z = first; z <= last; ++z) {
            REQUIRE(level.setTile(x, y, z, Tile::wood->id));
            if (isLit(x, z)) REQUIRE(level.setTile(x, y + 1, z, Tile::fire->id));
        }

    for (int t = 0; t < 400; ++t)
        level.tick();

    int spread = 0;
    int burnt = 0;
    for (int x = first; x <= last; ++x)
        for (int z = first; z <= last; ++z) {
            spread += !isLit(x, z) && level.getTile(x, y + 1, z) == Tile::fire->id;
            burnt += level.getTile(x, y, z) != Tile::wood->id;
        }
    CHECK(spread > 0);
    CHECK(burnt > 0);
}
