#include <doctest/doctest.h>

#include <string>

#include "LanguageAssets.h"
#include "TestFolder.h"
#include "locale/I18n.h"
#include "server/GameRulesFile.h"
#include "server/PropertiesFile.h"
#include "server/ServerFiles.h"
#include "world/Difficulty.h"
#include "world/settings/NewWorld.h"
#include "world/settings/SavedWorld.h"

namespace {

std::string join(const Properties& properties) {
    std::string text;
    for (const Property& property : properties)
        text += property.name + "=" + property.value + ";";
    return text;
}

} // namespace

TEST_CASE("One line of a properties file changes, the rest stays") {
    const TestFolder folder;
    const std::string path = folder.path + "/a.properties";
    folder.write("a.properties", "# mine\r\nport = 1\r\n\r\nseed=5\n");
    PropertiesFile file(path);
    CHECK(file.get("port") == "1");
    REQUIRE(file.set({"port", "2"}));
    CHECK(folder.read("a.properties").find("# mine") == 0);
    CHECK(folder.read("a.properties").find("port=2") != std::string::npos);
    CHECK(join(PropertiesFile(path).getAll()) == "port=2;seed=5;");
    CHECK_FALSE(file.set({"other", "2"}));
    // Its own change is no news
    CHECK_FALSE(file.reload());
    folder.write("a.properties", "port=3");
    CHECK(file.reload());
    CHECK(file.get("port") == "3");
    CHECK(file.get("seed").empty());
}

TEST_CASE("The rules of a server are in a file") {
    LanguageAssets assets;
    assets.files["lang/en_US.lang"] = "gamerule.keepInventory=Keep items\n"
                                      "gamerules.group.chat=Chat\ngamerule.worldNotices=World changes\n"
                                      "gamerules.notices.nobody=nobody\ngamerules.notices.anonymous=all, no name\n"
                                      "gamerules.notices.named=all, with name\n";
    I18n::loadLanguage(&assets, "en_US");
    const TestFolder folder;
    const std::string path = folder.path + "/gamerules.properties";
    NewWorld world;
    world.setGameType(GameType::Survival);
    world.setRule(WorldRule::KeepInventory, true);
    REQUIRE(GameRulesFile(path).addMissing(world));

    const std::string text = folder.read("gamerules.properties");
    CHECK(text.find("# Keep items (false, true)\nkeepInventory=true\n") != std::string::npos);
    CHECK(text.find("mobSpawning=\n") != std::string::npos);
    CHECK(text.find("serverPassword=false\n") != std::string::npos);
    CHECK(text.find("playerPasswords=true\n") != std::string::npos);
    CHECK(text.find("password.operators=\n") != std::string::npos);
    CHECK(
        text.find(
            "# Chat: World changes - nobody, all, no name, all, with name (nobody, anonymous, named)\n"
            "worldNotices=named\n"
        ) != std::string::npos
    );
    CHECK(text.find("playerNotices=anonymous\n") != std::string::npos);

    GameRulesFile file(path);
    CHECK(file.applyRules(world).empty());
    CHECK(world.getRule(WorldRule::PlayerPasswords));
    // It follows the mode while nobody has chosen
    world.setGameType(GameType::Creative);
    file.takeRules(world);
    CHECK(folder.read("gamerules.properties") == text);

    folder.write(
        "gamerules.properties",
        "pvp=false\nfallDamage=no\nfallDamige=false\nworldNotices=operators\nplayerNotices=nobody\n"
    );
    REQUIRE(file.reload());
    CHECK(join(file.applyRules(world)) == "worldNotices=operators;fallDamage=no;fallDamige=false;");
    CHECK(world.getNotices(NoticeTopic::World) == NoticeLevel::Named);
    CHECK(world.getNotices(NoticeTopic::Players) == NoticeLevel::Nobody);
    CHECK_FALSE(world.getRule(WorldRule::PlayerCombat));
    CHECK(world.getRule(WorldRule::FallDamage));
    REQUIRE(file.addMissing(world));
    CHECK(folder.read("gamerules.properties").starts_with("pvp=false\nfallDamage=no\nfallDamige=false\n"));
}

TEST_CASE("The files of a server and its world follow each other") {
    const TestFolder folder;
    OneWorld worlds(folder.path);
    LevelData data(LevelSettings(5, GameType::Survival), "world");
    data.setDifficulty(Difficulty::HARD);
    worlds.setLevelData("world", data);
    SavedWorld world(worlds, "world", Difficulty::NORMAL);

    // The world is hard because of an argument
    folder.write("server.properties", "gametype=survival\ndifficulty=normal\nport=1\n");
    PropertiesFile settingsFile(folder.path + "/server.properties");
    GameRulesFile rulesFile(folder.path + "/gamerules.properties");
    REQUIRE(rulesFile.addMissing(world));
    ServerFiles files(settingsFile, rulesFile);
    CHECK(files.update(world).empty());
    CHECK(settingsFile.get("difficulty") == "normal");

    // An operator
    world.setGameType(GameType::Creative);
    world.setRule(WorldRule::FireSpread, false);
    CHECK(files.update(world).empty());
    CHECK(
        join(PropertiesFile(folder.path + "/server.properties").getAll()) ==
        "gametype=creative;difficulty=normal;port=1;"
    );
    CHECK(folder.read("gamerules.properties").find("fireSpread=false\n") != std::string::npos);

    // The owner
    folder.write("server.properties", "gametype=creative\ndifficulty=easy\nport=x\n");
    folder.write("gamerules.properties", "fireSpread=true\npassword.operators=secret\n");
    CHECK(join(files.update(world)) == "port=x;");
    CHECK(world.getDifficulty() == Difficulty::EASY);
    CHECK(world.getRule(WorldRule::FireSpread));
    CHECK(world.hasPassword(HostPassword::Operator));
    CHECK(files.update(world).empty());
    CHECK(world.getGameType() == GameType::Creative);
}
