#pragma once

#include <string>
#include <vector>

#include "../world/settings/LevelDataSettings.h"
#include "../world/settings/WorldPlayers.h"

class Level;
class Player;
class WorldHost;

// The world that this game or a dedicated server runs, for its own pages
class HostWorld : public LevelDataSettings, public WorldPlayers
{
public:
    HostWorld(Level& level, WorldHost& host);

    void setGameType(int gameType) override;
    void setDifficulty(int difficulty) override;
    void say(const std::string& text) override;

    std::vector<WorldPlayer> getPlayers() const override;
    int getMaxPlayers() const override;
    bool canSetGameType(const WorldPlayer& player) const override { return true; }
    void setPlayerGameType(int id, int gameType) override;

protected:
    LevelData& getData() override;
    void applyRule(WorldRule rule, bool isOn) override;
    void changed() override;

private:
    Player* find(int id) const;

    Level& level;
    WorldHost& host;
};
