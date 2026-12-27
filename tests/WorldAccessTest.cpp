#include <doctest/doctest.h>

#include <vector>

#include "TestFolder.h"
#include "world/Difficulty.h"
#include "world/entity/player/PlayerTags.h"
#include "world/settings/SavedWorld.h"

TEST_CASE("The pages of a closed world change its files") {
    const TestFolder folder;
    OneWorld worlds(folder.path);
    CHECK_FALSE(SavedWorld(worlds, "world", Difficulty::EASY).canEdit());

    CompoundTag host;
    host.putString(PlayerTags::Name, "Host");
    LevelData data(LevelSettings(5, GameType::Survival), "Old name");
    data.setLoadedPlayerTag(host);
    worlds.setLevelData("world", data);
    CompoundTag guest;
    guest.putString(PlayerTags::Name, "Guest");
    PlayerStorage(folder.path).write(42, guest);
    // Saved by an older version
    PlayerStorage(folder.path).write(43, CompoundTag());

    SavedWorld world(worlds, "world", Difficulty::EASY);
    REQUIRE(world.canEdit());
    CHECK(world.getDifficulty() == Difficulty::EASY);
    std::vector<WorldPlayer> players = world.getPlayers();
    REQUIRE(players.size() == 3);
    CHECK(players[0].isSelf);
    CHECK(players[1].name == "Guest");
    CHECK(players[2].name.empty());

    world.setName("New name");
    world.setPlayerGameType(players[0].id, GameType::Creative);
    world.setRule(WorldRule::KeepInventory, true);
    world.setPlayerGameType(42, GameType::Creative);

    SavedWorld again(worlds, "world", Difficulty::HARD);
    CHECK(again.getName() == "New name");
    CHECK(again.getSeed() == 5);
    CHECK(again.getDifficulty() == Difficulty::EASY);
    CHECK(again.getRule(WorldRule::KeepInventory));
    players = again.getPlayers();
    CHECK(players[0].ownGameType == GameType::Creative);
    CHECK(players[0].name == "Host");
    CHECK(players[1].ownGameType == GameType::Creative);

    again.setPlayerGameType(42, GameType::Undefined);
    CHECK(PlayerTags::getGameType(*PlayerStorage(folder.path).read(42)) == GameType::Undefined);
}
