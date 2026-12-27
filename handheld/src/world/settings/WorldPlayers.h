#pragma once

#include <string>
#include <vector>

#include "../level/LevelSettings.h"

struct WorldPlayer {
    // For the calls of WorldPlayers
    int id = 0;
    // Empty when a guest was saved by an older version
    std::string name;
    // Undefined: plays in the mode of the world
    int ownGameType = GameType::Undefined;
    // The one who looks at the list
    bool isSelf = false;
};

// The players of a world as its pages show them: of a closed one, or of the one that is being played
class WorldPlayers
{
public:
    virtual ~WorldPlayers() = default;

    virtual std::vector<WorldPlayer> getPlayers() const = 0;
    /// Together with the host, 0 for a closed world
    virtual int getMaxPlayers() const = 0;

    virtual bool canSetGameType(const WorldPlayer& player) const = 0;
    /// Undefined for the mode of the world
    virtual void setPlayerGameType(int id, int gameType) = 0;
};
