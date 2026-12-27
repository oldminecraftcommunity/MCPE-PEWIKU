#ifndef NET_MINECRAFT_WORLD_LEVEL__LevelSettings_H__
#define NET_MINECRAFT_WORLD_LEVEL__LevelSettings_H__

//package net.minecraft.world.level;

#include <optional>
#include <string>
#include "rules/WorldRules.h"

namespace GameType {
const int Undefined = -1;
const int Survival = 0;
const int Creative = 1;

const int Default = Creative;
} // namespace GameType

class LevelSettings
{
public:
    LevelSettings(long seed, int gameType, std::optional<int> difficulty = std::nullopt, const WorldRules& rules = {})
        : seed(seed), gameType(gameType), difficulty(difficulty), rules(rules) {}
    static LevelSettings None() { return LevelSettings(-1, -1); }

    long getSeed() const { return seed; }

    int getGameType() const { return gameType; }

    // Empty: the game that opens the world decides
    std::optional<int> getDifficulty() const { return difficulty; }
    const WorldRules& getRules() const { return rules; }

    /// @return The number in the text, a hash of other text, a new seed for an empty one
    static int parseSeed(const std::string& text);

    //
    // Those two should actually not be here
    // @todo: Move out when we add LevelSettings.cpp :p
    //
    static int validateGameType(int gameType) {
        switch (gameType) {
        case GameType::Creative:
        case GameType::Survival: return gameType;
        }
        return GameType::Default;
    }

    static std::string gameTypeToString(int gameType) {
        if (gameType == GameType::Survival) return "Survival";
        if (gameType == GameType::Creative) return "Creative";
        return "Undefined";
    }

private:
    const long seed;
    const int gameType;
    const std::optional<int> difficulty;
    const WorldRules rules;
};

#endif /*NET_MINECRAFT_WORLD_LEVEL__LevelSettings_H__*/
