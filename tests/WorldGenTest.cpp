#include <doctest/doctest.h>

#include <string>

#include "Golden.h"
#include "SharedConstants.h"
#include "TestWorld.h"
#include "client/multiplayer/MultiPlayerLevel.h"
#include "server/ServerLevel.h"
#include "world/level/LevelSettings.h"
#include "world/level/chunk/LevelChunk.h"
#include "world/level/storage/MemoryLevelStorage.h"

namespace {

template <class LevelType> struct NewWorld {
    explicit NewWorld(long seed, bool isClientSide = false)
        : level(&storage, "golden", LevelSettings(seed, GameType::Creative), SharedConstants::GeneratorVersion) {
        level.isClientSide = isClientSide;
        generateWorld(level);
    }

    MemoryLevelStorage storage;
    LevelType level;
};

} // namespace

TEST_CASE("A new world matches its golden file") {
    for (long seed : {1L, -987654321L, 2147483647L}) {
        CAPTURE(seed);
        NewWorld<ServerLevel> world(seed);
        checkGolden("seed-" + std::to_string(seed), worldHashes(world.level));
    }
}

TEST_CASE("The host marks what a guest does not create by itself") {
    const long seed = -987654321L; // gravel falls into the caves
    NewWorld<ServerLevel> host(seed);
    NewWorld<MultiPlayerLevel> guest(seed, true);

    int different = 0, unmarked = 0;
    for (int x = 0; x < LEVEL_WIDTH; ++x)
        for (int z = 0; z < LEVEL_DEPTH; ++z) {
            LevelChunk* hostChunk = host.level.getChunkAt(x, z);
            LevelChunk* guestChunk = guest.level.getChunkAt(x, z);
            const int xInChunk = x % CHUNK_WIDTH, zInChunk = z % CHUNK_DEPTH;
            const int marks = hostChunk->updateMap[xInChunk + zInChunk * CHUNK_WIDTH];
            for (int y = 0; y < LEVEL_HEIGHT; ++y) {
                if (hostChunk->getTile(xInChunk, y, zInChunk) == guestChunk->getTile(xInChunk, y, zInChunk)) continue;
                ++different;
                if ((marks & 1 << y / 16) == 0) ++unmarked;
            }
        }
    CHECK(different == 2 * 23); // 23 blocks have left their places and taken others
    CHECK(unmarked == 0);
}
