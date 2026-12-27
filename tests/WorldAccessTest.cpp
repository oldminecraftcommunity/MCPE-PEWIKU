#include <doctest/doctest.h>

#include "TestFolder.h"
#include "world/Difficulty.h"
#include "world/settings/SavedWorld.h"

TEST_CASE("The pages of a closed world change its files") {
    const TestFolder folder;
    OneWorld worlds(folder.path);
    CHECK_FALSE(SavedWorld(worlds, "world", Difficulty::EASY).canEdit());

    LevelData data(LevelSettings(5, GameType::Survival), "Old name");
    worlds.setLevelData("world", data);

    SavedWorld world(worlds, "world", Difficulty::EASY);
    REQUIRE(world.canEdit());
    CHECK(world.getDifficulty() == Difficulty::EASY);
    world.setName("New name");
    world.setRule(WorldRule::KeepInventory, true);

    SavedWorld again(worlds, "world", Difficulty::HARD);
    CHECK(again.getName() == "New name");
    CHECK(again.getSeed() == 5);
    CHECK(again.getDifficulty() == Difficulty::EASY);
    CHECK(again.getRule(WorldRule::KeepInventory));
}
