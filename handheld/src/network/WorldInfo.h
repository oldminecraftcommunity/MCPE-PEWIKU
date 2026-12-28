#pragma once

#include <string>
#include <vector>

#include "../world/level/LevelSettings.h"
#include "../world/level/rules/ChatNotices.h"
#include "../world/settings/WorldPlayers.h"

// What the host tells about the world to a guest of Pewiku. The difficulty is in AdventureSettingsPacket
struct WorldInfo {
    std::string name;
    int gameType = GameType::Default;
    // WorldRules::getBits
    unsigned int rules = 0;
    int maxPlayers = 0;
    // The id is Entity::entityId
    std::vector<WorldPlayer> players;
    // Only for an operator
    std::vector<BannedPlayer> bans;
    std::vector<WorldPlayer> awayPlayers;
    ChatNotices notices;
};

// What an operator asks the host to do
struct WorldRequest {
    // The numbers go over the network
    enum class Kind : unsigned char {
        SetGameType,
        SetDifficulty,
        // id is the rule
        SetRule,
        ResetRules,
        SetPlayerGameType,
        // value is the PlayerAction
        Act,
        Ban,
        Unban,
        Say,
    };

    Kind kind = Kind::Say;
    int id = 0;
    int value = 0;
    std::string text = {};
};
