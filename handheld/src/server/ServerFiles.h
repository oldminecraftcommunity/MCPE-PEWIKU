#pragma once

#include <optional>

#include "GameRulesFile.h"
#include "PropertiesFile.h"
#include "ServerSettings.h"

// While a dedicated server runs its owner changes the world in the files and the operators change it from the game.
// What one side has changed goes to the other
class ServerFiles
{
public:
    /// @param settingsFile Already has all the lines
    ServerFiles(PropertiesFile& settingsFile, GameRulesFile& rulesFile);

    /// To be called now and then
    /// @return The lines that were changed and do not fit
    Properties update(WorldSettings& world);

private:
    void takeSettings(const WorldSettings& world);
    Properties applySettings(WorldSettings& world);

    PropertiesFile& settingsFile;
    GameRulesFile& rulesFile;
    ServerSettings inFile;
    // The world after the last call. The arguments of the command line are not in the file and must not get there
    std::optional<int> gameType, difficulty;
};
