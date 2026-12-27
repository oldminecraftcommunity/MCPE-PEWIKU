#pragma once

#include <string>
#include <vector>

#include "../world/settings/LevelDataSettings.h"
#include "../world/settings/WorldPlayers.h"

class Level;
class Player;
class WorldAccess;
class WorldHost;

// The world that this game or a dedicated server runs, for its own pages
class HostWorld : public LevelDataSettings, public WorldPlayers
{
public:
    HostWorld(Level& level, WorldAccess& access, WorldHost& host);

    void setGameType(int gameType) override;
    void setDifficulty(int difficulty) override;
    void say(const std::string& text) override;

    bool canEditEntry() const override { return true; }
    bool hasPassword(HostPassword password) const override;
    void setPassword(HostPassword password, const std::string& text) override;

    std::vector<WorldPlayer> getPlayers() const override;
    int getMaxPlayers() const override;
    std::vector<BannedPlayer> getBans() const override;
    bool canBan() const override { return true; }
    bool can(PlayerAction action, const WorldPlayer& player) const override;
    void act(PlayerAction action, int id) override;
    bool canSetGameType(const WorldPlayer& player) const override;
    void setPlayerGameType(int id, int gameType) override;
    void ban(const std::string& name) override;
    void unban(const std::string& name) override;

    /// A guest may be banned or an operator since it began to enter
    void checkAccess(Player& player);

protected:
    LevelData& getData() override;
    void applyRule(WorldRule rule, bool isOn) override;
    void changed() override;

private:
    Player* find(int id) const;

    Level& level;
    WorldAccess& access;
    WorldHost& host;
};
