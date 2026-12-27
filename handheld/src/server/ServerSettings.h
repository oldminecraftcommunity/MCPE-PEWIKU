#pragma once

#include <string>
#include <vector>
#include "PropertiesFile.h"
#include "../world/Difficulty.h"
#include "../world/level/LevelSettings.h"

// What the owner of a dedicated server chooses. Each setting is a line of server.properties, such as
// `port=19132`, and an argument of the command line: `--port 19132`
class ServerSettings
{
public:
    struct Setting {
        Property property;
        // In the current language, see I18n
        std::string description;
    };

    /// The settings before the owner chooses any. The world in the folder, if there is one, keeps its game type and
    /// difficulty
    static ServerSettings getDefaults(const std::string& worldFolder);

    /// @return The properties that are not settings or have a value that does not fit
    Properties read(const Properties& properties);
    std::vector<Setting> getAll() const;

    std::string language = "en_US";
    std::string levelName = "level";
    std::string levelDir = "level";
    int port = 19132;
    int maxPlayers = 16;
    int gameType = GameType::Survival;
    int difficulty = Difficulty::NORMAL;
    std::string seed;
    // Asks the router to open the port to the internet
    bool upnp = false;

private:
    template <class Settings, class Visitor> static void visit(Settings& settings, Visitor& visitor);
};
