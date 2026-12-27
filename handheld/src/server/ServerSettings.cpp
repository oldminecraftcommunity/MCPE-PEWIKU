#include "ServerSettings.h"
#include <algorithm>
#include <cerrno>
#include <cstdlib>
#include "../locale/I18n.h"
#include "../world/level/storage/ExternalFileLevelStorage.h"
#include "../world/level/storage/LevelData.h"

namespace {

// The value of a setting is the index of its name
using Names = std::vector<std::string>;
const Names GameTypes = {"survival", "creative"};
const Names Difficulties = {"peaceful", "easy", "normal", "hard", "nightmare"};
const Names Booleans = {"false", "true"};

// Puts a property into the setting with its name
class Reader
{
public:
    explicit Reader(const Property& property) : property(property) {}

    void operator()(const char* name, std::string& value, size_t minLength) {
        if (name != property.name || property.value.length() < minLength) return;
        value = property.value;
        isRead = true;
    }

    void operator()(const char* name, int& value, int min, int max) {
        if (name != property.name) return;
        char* end;
        errno = 0;
        const long number = std::strtol(property.value.c_str(), &end, 10);
        if (end == property.value.c_str() || *end || errno || number < min || number > max) return;
        value = (int)number;
        isRead = true;
    }

    void operator()(const char* name, int& value, const Names& names) {
        if (name != property.name) return;
        const auto it = std::find(names.begin(), names.end(), property.value);
        if (it == names.end()) return;
        value = (int)(it - names.begin());
        isRead = true;
    }

    void operator()(const char* name, bool& value) {
        int index = value;
        (*this)(name, index, Booleans);
        value = index != 0;
    }

    bool isRead = false;

private:
    const Property& property;
};

class Writer
{
public:
    void operator()(const char* name, const std::string& value, size_t) { add(name, value, ""); }
    void operator()(const char* name, int value, int min, int max) {
        add(name, std::to_string(value), std::to_string(min) + " - " + std::to_string(max));
    }
    void operator()(const char* name, int value, const Names& names) {
        std::string choices;
        for (const std::string& choice : names)
            choices += (choices.empty() ? "" : ", ") + choice;
        add(name, names[value], choices);
    }
    void operator()(const char* name, bool value) { (*this)(name, (int)value, Booleans); }

    std::vector<ServerSettings::Setting> settings;

private:
    void add(const std::string& name, const std::string& value, const std::string& choices) {
        std::string description = I18n::get("server.setting." + name);
        if (!choices.empty()) description += " (" + choices + ")";
        settings.push_back({{name, value}, description});
    }
};

} // namespace

// The only list of settings: the file, the command line and the help go through it
template <class Settings, class Visitor> void ServerSettings::visit(Settings& settings, Visitor& visitor) {
    visitor("language", settings.language, 1);
    visitor("levelname", settings.levelName, 1);
    visitor("leveldir", settings.levelDir, 1);
    visitor("port", settings.port, 1, 65535);
    visitor("maxplayers", settings.maxPlayers, 1, 100);
    visitor("gametype", settings.gameType, GameTypes);
    visitor("difficulty", settings.difficulty, Difficulties);
    visitor("seed", settings.seed, 0);
    visitor("upnp", settings.upnp);
}

ServerSettings ServerSettings::getDefaults(const std::string& worldFolder) {
    ServerSettings defaults;
    LevelData world;
    if (!ExternalFileLevelStorage::readLevelData(worldFolder, world)) return defaults;
    defaults.gameType = LevelSettings::validateGameType(world.getGameType());
    if (world.hasDifficulty()) defaults.difficulty = world.getDifficulty();
    return defaults;
}

Properties ServerSettings::read(const Properties& properties) {
    Properties rejected;
    for (const Property& property : properties) {
        Reader reader(property);
        visit(*this, reader);
        if (!reader.isRead) rejected.push_back(property);
    }
    return rejected;
}

std::vector<ServerSettings::Setting> ServerSettings::getAll() const {
    Writer writer;
    visit(*this, writer);
    return writer.settings;
}
