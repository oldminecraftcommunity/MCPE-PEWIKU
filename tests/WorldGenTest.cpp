#include <doctest/doctest.h>

#include <memory>
#include <string>

#include "Golden.h"
#include "SharedConstants.h"
#include "TestWorld.h"
#include "server/ServerLevel.h"
#include "world/level/LevelSettings.h"
#include "world/level/storage/MemoryLevelStorage.h"

namespace {

std::string newWorldHashes(long seed) {
    initWorldStatics();
    MemoryLevelStorage storage;
    std::unique_ptr<ServerLevel> level(
        new ServerLevel(&storage, "golden", LevelSettings(seed, GameType::Creative), SharedConstants::GeneratorVersion)
    );
    generateWorld(*level);
    return worldHashes(*level);
}

} // namespace

TEST_CASE("A new world matches its golden file") {
    for (long seed : {1L, -987654321L, 2147483647L}) {
        CAPTURE(seed);
        checkGolden("seed-" + std::to_string(seed), newWorldHashes(seed));
    }
}
