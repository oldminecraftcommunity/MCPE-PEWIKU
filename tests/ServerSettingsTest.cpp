#include <doctest/doctest.h>

#include <cstdio>
#include <filesystem>
#include <fstream>
#include <iterator>
#include <string>
#include <vector>

#include "LanguageAssets.h"
#include "locale/I18n.h"
#include "server/ArgumentsSettings.h"
#include "server/PropertiesFile.h"
#include "server/ServerSettings.h"
#include "world/level/storage/ExternalFileLevelStorage.h"
#include "world/level/storage/LevelData.h"

namespace {

const char* const Path = "server_test.properties";

void write(const std::string& text) {
    std::ofstream(Path, std::ios::binary) << text;
}

std::string readAll() {
    std::ifstream file(Path);
    return std::string((std::istreambuf_iterator<char>(file)), std::istreambuf_iterator<char>());
}

std::string join(const Properties& properties) {
    std::string text;
    for (const Property& property : properties)
        text += property.name + "=" + property.value + ";";
    return text;
}

ArgumentsSettings parse(std::vector<std::string> arguments) {
    arguments.insert(arguments.begin(), "pewiku_server");
    std::vector<char*> pointers;
    for (std::string& argument : arguments)
        pointers.push_back(&argument[0]);
    return ArgumentsSettings((int)pointers.size(), pointers.data());
}

} // namespace

TEST_CASE("The lines of a properties file") {
    write(
        "\xef\xbb\xbf"
        "port = 1 \r\n# port=2\r\n\r\nno separator\r\nlevelname=a=b\nseed="
    );
    const PropertiesFile file(Path);
    CHECK(join(file.getAll()) == "port=1;levelname=a=b;seed=;");
    CHECK(file.has("seed"));
    CHECK_FALSE(file.has("no separator"));
    std::remove(Path);

    CHECK(PropertiesFile(Path).getAll().empty());
}

TEST_CASE("A properties file keeps the text of its owner") {
    std::remove(Path);
    PropertiesFile file(Path);
    REQUIRE(file.append({"port", "1"}, "The port"));
    CHECK(readAll() == "# The port\nport=1\n");

    write("# mine\nport=2");
    PropertiesFile owned(Path);
    REQUIRE(owned.append({"seed", ""}, "The seed"));
    CHECK(readAll() == "# mine\nport=2\n# The seed\nseed=\n");
    CHECK(join(PropertiesFile(Path).getAll()) == "port=2;seed=;");
    CHECK(owned.has("seed"));
    std::remove(Path);

    CHECK_FALSE(PropertiesFile("no such folder/file").append({"port", "1"}, ""));
}

TEST_CASE("Server settings take only the values that fit") {
    ServerSettings settings;
    const Properties right = {
        {"levelname", "\xd0\x9c\xd0\xb8\xd1\x80"},
        {"port", "19133"},
        {"maxplayers", "100"},
        {"gametype", "survival"},
        {"difficulty", "hard"},
        {"seed", ""},
        {"upnp", "true"}
    };
    CHECK(settings.read(right).empty());
    CHECK(settings.levelName == "\xd0\x9c\xd0\xb8\xd1\x80");
    CHECK(settings.port == 19133);
    CHECK(settings.maxPlayers == 100);
    CHECK(settings.gameType == GameType::Survival);
    CHECK(settings.difficulty == Difficulty::HARD);
    CHECK(settings.upnp);

    const Properties wrong = {
        {"levelname", ""}, {"port", "0"},        {"port", "65536"}, {"port", "99999999999"}, {"port", "1x"},
        {"port", ""},      {"maxplayers", "-1"}, {"gametype", "1"}, {"difficulty", "Hard"},  {"upnp", "1"},
        {"upnp", "yes"},   {"prot", "1"},        {"", ""}
    };
    CHECK(join(settings.read(wrong)) == join(wrong));
    CHECK(settings.port == 19133);
    CHECK(settings.levelName == "\xd0\x9c\xd0\xb8\xd1\x80");
    CHECK(settings.upnp);
}

TEST_CASE("A server is for survival unless its world is of another game type") {
    const std::string folder = "server-settings-test";
    const auto defaultFor = [&](int gameTypeOfWorld) {
        std::filesystem::create_directory(folder);
        LevelData world(LevelSettings(1, gameTypeOfWorld), "world");
        ExternalFileLevelStorage::saveLevelData(folder, world, nullptr);
        return ServerSettings::getDefaults(folder).gameType;
    };
    std::filesystem::remove_all(folder);
    CHECK(ServerSettings::getDefaults(folder).gameType == GameType::Survival);
    CHECK(defaultFor(GameType::Creative) == GameType::Creative);
    CHECK(defaultFor(GameType::Survival) == GameType::Survival);
    CHECK(defaultFor(77) == GameType::Creative);
    std::filesystem::remove_all(folder);
}

TEST_CASE("Server settings read what they write") {
    LanguageAssets assets;
    assets.files["lang/en_US.lang"] = "server.setting.port=The port\nserver.setting.gametype=The game\n";
    I18n::loadLanguage(&assets, "en_US");

    ServerSettings settings;
    settings.language = "ru_CIS";
    settings.port = 5;
    settings.gameType = GameType::Survival;
    settings.difficulty = Difficulty::PEACEFUL;
    settings.seed = "seed";
    settings.upnp = true;

    Properties written;
    for (const ServerSettings::Setting& setting : settings.getAll()) {
        written.push_back(setting.property);
        if (setting.property.name == "port") CHECK(setting.description == "The port (1 - 65535)");
        if (setting.property.name == "gametype") CHECK(setting.description == "The game (survival, creative)");
    }
    ServerSettings read;
    CHECK(read.read(written).empty());
    Properties again;
    for (const ServerSettings::Setting& setting : read.getAll())
        again.push_back(setting.property);
    CHECK(join(again) == join(written));
    CHECK(
        join(written) == "language=ru_CIS;levelname=level;leveldir=level;port=5;maxplayers=16;"
                         "gametype=survival;difficulty=peaceful;seed=seed;upnp=true;"
    );
}

TEST_CASE("The command line of the server") {
    const ArgumentsSettings none = parse({});
    CHECK(none.getExternalPath() == ".");
    CHECK(none.getCachePath() == ".");
    CHECK_FALSE(none.getShowHelp());
    CHECK(none.getServerSettings().empty());

    const ArgumentsSettings some =
        parse({"--cachepath", "cache", "--port", "5", "--help", "--externalpath", "worlds", "--seed"});
    CHECK(some.getCachePath() == "cache");
    CHECK(some.getExternalPath() == "worlds");
    CHECK(some.getShowHelp());
    CHECK(join(some.getServerSettings()) == "port=5;seed=;");
}

TEST_CASE("The seed of a world") {
    CHECK(LevelSettings::parseSeed(" 42 ") == 42);
    CHECK(LevelSettings::parseSeed("-7") == -7);
    CHECK(LevelSettings::parseSeed("abc") == 96354);
    CHECK(LevelSettings::parseSeed(" ") != 0);
}
