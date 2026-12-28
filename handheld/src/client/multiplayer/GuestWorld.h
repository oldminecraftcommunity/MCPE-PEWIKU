#pragma once

#include <optional>
#include <string>
#include <vector>

#include "../../network/WorldInfo.h"
#include "../../world/settings/WorldPlayers.h"
#include "../../world/settings/WorldSettings.h"

class IRakNetInstance;
class Level;
class Player;

// The world of a host as its guest sees it. An operator asks the host for the changes and sees them when the host
// has made them
class GuestWorld : public WorldSettings, public WorldPlayers
{
public:
    /// @param serverName, maxPlayers From the server list, for hosts that do not send WorldInfo
    GuestWorld(Level& level, const Player& self, IRakNetInstance& network, std::string serverName, int maxPlayers);

    void receive(WorldInfo newInfo);
    void receiveDifficulty() { knowsDifficulty = true; }

    std::string getName() const override;
    int getGameType() const override;
    std::optional<int> getDifficulty() const override;
    WorldRules getRules() const override;
    bool knows(WorldRule rule) const override;

    bool canEdit() const override;
    void setGameType(int gameType) override;
    void setDifficulty(int difficulty) override;
    void setRule(WorldRule rule, bool isOn) override;
    void resetRules() override;
    void say(const std::string& text) override;

    std::vector<WorldPlayer> getPlayers() const override;
    std::vector<WorldPlayer> getAwayPlayers() const override;
    int getMaxPlayers() const override;
    std::vector<BannedPlayer> getBans() const override;
    bool canBan() const override { return canEdit(); }
    bool can(PlayerAction action, const WorldPlayer& player) const override;
    void act(PlayerAction action, int id) override;
    bool canSetGameType(const WorldPlayer& player) const override;
    void setPlayerGameType(int id, int gameType) override;
    void ban(const std::string& name) override;
    void unban(const std::string& name) override;

private:
    PlayerRole getOwnRole() const;
    void ask(WorldRequest request);

    Level& level;
    const Player& self;
    IRakNetInstance& network;
    const std::string serverName;
    const int maxPlayers;
    // Not from MCPE 0.8.1
    std::optional<WorldInfo> info;
    bool knowsDifficulty = false;
};
