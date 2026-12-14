#include <doctest/doctest.h>

#include "LanguageAssets.h"
#include "client/gui/screens/play/PlayListText.h"
#include "nbt/CompoundTag.h"
#include "network/ExternalServerFile.h"
#include "world/level/LevelSettings.h"
#include "world/level/storage/LevelData.h"
#include "world/level/storage/LevelStorageSource.h"

#include <cstdio>
#include <set>

namespace {

class FakeLevels : public LevelStorageSource {
public:
    std::set<std::string> ids;

    std::string getName() override { return "fake"; }
    LevelStorage* selectLevel(const std::string&, bool) override { return nullptr; }
    bool isNewLevelIdAcceptable(const std::string& id) override { return ids.count(id) == 0; }
    void clearAll() override {}
    void deleteLevel(const std::string&) override {}
    void renameLevel(const std::string&, const std::string&) override {}
    bool isConvertible(const std::string&) override { return false; }
    bool requiresConversion(const std::string&) override { return false; }
    bool convertLevel(const std::string&, ProgressListener*) override { return false; }
};

} // namespace

TEST_CASE("A line of the server file gives the same server back") {
    ExternalServer server;
    REQUIRE(ExternalServerFile::parse("3:Home: the first:play.example.org:19132", server));
    CHECK(server.id == 3);
    CHECK(server.name == "Home: the first");
    CHECK(server.address == "play.example.org");
    CHECK(server.port == 19132);
    CHECK(ExternalServerFile::format(server) == "3:Home: the first:play.example.org:19132");
}

TEST_CASE("Broken lines of the server file are skipped") {
    ExternalServer server;
    for (const char* line : {"", "1", "1:name", "1:name:19132", "1::host:19132", "1:name::19132",
                             "1:name:host:", "1:name:host:0", "1:name:host:65536", "1:name:host:port"}) {
        CAPTURE(line);
        CHECK_FALSE(ExternalServerFile::parse(line, server));
    }
}

TEST_CASE("Added and removed servers are still there after a restart") {
    const char* path = "external_servers_test.txt";
    std::remove(path);
    ExternalServerFile file;
    file.load(path);
    file.add("One", "10.0.0.1", 19132);
    file.add("Two", "10.0.0.2", 19133);
    file.add("Three", "10.0.0.3", 19134);
    file.remove(1);

    ExternalServerFile restarted;
    restarted.load(path);
    REQUIRE(restarted.getServers().size() == 2);
    CHECK(restarted.getServers()[0].name == "One");
    CHECK(restarted.getServers()[1].address == "10.0.0.3");
    restarted.add("Four", "10.0.0.4", 19135);
    CHECK(restarted.getServers().back().id == 3);
    std::remove(path);
}

TEST_CASE("World size uses the unit that fits") {
    LanguageAssets assets;
    assets.files["lang/en_US.lang"] = "playscreen.size.megabytes=%1 MB\nplayscreen.size.gigabytes=%1 GB\n";
    I18n::loadLanguage(&assets, "en_US");
    CHECK(PlayListText::size(0) == "0.00 MB");
    CHECK(PlayListText::size(512 * 1024) == "0.50 MB");
    CHECK(PlayListText::size(3 * 1024 * 1024) == "3.0 MB");
    CHECK(PlayListText::size(1536LL * 1024 * 1024) == "1.500 GB");
}

TEST_CASE("The time of the last game changes its text with the days") {
    const std::int64_t day = 24 * 60 * 60, now = 1000 * day;
    CHECK(PlayListText::lastPlayed(now, 0).empty());
    std::set<std::string> texts;
    for (const std::int64_t days : {0, 1, 2, 7, 28})
        texts.insert(PlayListText::lastPlayed(now, now - days * day));
    CHECK(texts.size() == 5);
    CHECK(PlayListText::lastPlayed(now, now - day + 1) == PlayListText::lastPlayed(now, now));
    CHECK(PlayListText::lastPlayed(now, now - 365 * day) == PlayListText::lastPlayed(now, now - 28 * day));
}

TEST_CASE("The folder of a new world has a safe and unused name") {
    FakeLevels levels;
    CHECK(levels.createUniqueLevelId(" My World! ") == "My World");
    CHECK(levels.createUniqueLevelId("../a/b") == "ab");
    CHECK(levels.createUniqueLevelId("\xd0\x9c\xd0\xb8\xd1\x80") == "world");
    levels.ids = {"world", "world-"};
    CHECK(levels.createUniqueLevelId("") == "world--");
}

TEST_CASE("A creative world has no enemies") {
    LevelData data(LevelSettings(1, GameType::Survival), "Mode", 0);
    CHECK(data.getSpawnMobs());
    data.setGameType(GameType::Creative);
    CHECK_FALSE(data.getSpawnMobs());
    data.setGameType(GameType::Survival);
    CHECK(data.getSpawnMobs());
}

TEST_CASE("Level data keeps the seed and the time of Always Day") {
    LevelData data(LevelSettings(-2147483647, 1), "Day", 0);
    CHECK(data.getStopTime() == -1);
    data.setStopTime(5000);
    CompoundTag* tag = data.createTag();
    LevelData loaded(tag);
    CHECK(loaded.getSeed() == -2147483647);
    CHECK(loaded.getStopTime() == 5000);

    CompoundTag old;
    CHECK(LevelData(&old).getStopTime() == -1);
    tag->deleteChildren();
    delete tag;
}
