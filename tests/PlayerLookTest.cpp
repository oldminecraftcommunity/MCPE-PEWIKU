#include <doctest/doctest.h>

#include "SharedConstants.h"
#include "TestWorld.h"
#include "server/ServerLevel.h"
#include "world/entity/player/Player.h"
#include "world/level/LevelSettings.h"
#include "world/level/storage/MemoryLevelStorage.h"

TEST_CASE("A loaded player keeps looking up or down, a respawned one looks ahead") {
    initWorldStatics();
    MemoryLevelStorage storage;
    ServerLevel level(&storage, "look", LevelSettings(1, GameType::Creative), SharedConstants::GeneratorVersion);
    Player player(&level, true);

    player.moveTo(128.5f, 100.0f, 128.5f, 90.0f, -35.0f);
    player.resetPos(false);
    CHECK(player.xRot == -35.0f);
    CHECK(player.yRot == 90.0f);

    player.resetPos(true);
    CHECK(player.xRot == 0.0f);
}
