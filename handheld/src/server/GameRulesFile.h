#pragma once

#include <optional>
#include <string>

#include "PropertiesFile.h"

class WorldSettings;
enum class WorldRule;

// gamerules.properties: the rules of the world of a dedicated server, `pvp=true`, who reads the notices of the chat,
// `worldNotices=named`, and the passwords of its owner. An empty value is the usual one
class GameRulesFile
{
public:
    explicit GameRulesFile(const std::string& path);

    /// Adds the lines that the file lacks, with the rules of the world as they are
    /// @return False when the file cannot be written
    bool addMissing(const WorldSettings& world);

    /// @return False when the file is the same as it was
    bool reload() { return file.reload(); }
    /// @return The lines that are not rules or have a value that does not fit
    Properties applyRules(WorldSettings& world) const;
    void applyPasswords(WorldSettings& world) const;
    /// Takes the rules that were changed from the game
    void takeRules(const WorldSettings& world);

private:
    // Nothing when the value does not fit
    std::optional<bool> getValue(WorldRule rule, const WorldSettings& world) const;

    PropertiesFile file;
};
