#pragma once

#include <optional>
#include <string>
#include <vector>

#include "../network/DisconnectReason.h"
#include "../network/WorldInfo.h"
#include "../network/WorldNotice.h"
#include "../world/settings/LevelDataSettings.h"
#include "../world/settings/SavedGuests.h"
#include "../world/settings/WorldPlayers.h"

class Level;
class Player;
class WorldAccess;
class WorldHost;

// The world that this game or a dedicated server runs, for its own pages and for the requests of operators
class HostWorld : public LevelDataSettings, public WorldPlayers
{
public:
    /// @param folder Of the world, empty when nothing is saved
    HostWorld(Level& level, const std::string& folder, WorldAccess& access, WorldHost& host);

    void setGameType(int gameType) override;
    void setDifficulty(int difficulty) override;
    void setRule(WorldRule rule, bool isOn) override;
    void resetRules() override;
    void say(const std::string& text) override;

    bool canEditEntry() const override { return true; }
    bool hasPassword(HostPassword password) const override;
    void setPassword(HostPassword password, const std::string& text) override;

    std::vector<WorldPlayer> getPlayers() const override;
    std::vector<WorldPlayer> getAwayPlayers() const override;
    int getMaxPlayers() const override;
    std::vector<BannedPlayer> getBans() const override;
    bool canBan() const override { return true; }
    bool can(PlayerAction action, const WorldPlayer& player) const override;
    void act(PlayerAction action, int id) override;
    bool canSetGameType(const WorldPlayer& player) const override;
    void setPlayerGameType(int id, int gameType) override;
    void ban(const std::string& name) override;
    void unban(const std::string& name) override;

    WorldInfo getInfoFor(const Player& guest) const;
    /// Once a tick: a new password begins to work when its mark is ready
    void tick();
    /// Does nothing if the guest is not an operator
    void carryOut(const WorldRequest& request, const Player& from);
    /// Takes the changes that were made in the files by hand
    void reload();
    /// A guest may be banned or an operator since it began to enter
    void checkAccess(Player& player);
    /// Before the guest leaves the level, when its character is saved
    void guestLeaves(const Player& player);
    /// What has happened without the host or an operator
    void tellEveryone(const WorldNotice& notice, const Player* except = nullptr);

protected:
    LevelData& getData() override;
    void applyRule(WorldRule rule, bool isOn) override;
    void changed() override;

private:
    // Who makes the changes: the host, or an operator while its request is being carried out
    struct Actor {
        PlayerRole role = PlayerRole::Host;
        int id = 0;
        std::string name = {};
    };

    void execute(const WorldRequest& request);
    bool isActor(const Player& player) const;
    std::string getActorName() const;

    // The lists or the passwords are new
    void accessChanged();
    Player* find(int id) const;
    Player* find(const std::string& nick) const;
    std::optional<WorldPlayer> findAway(int id) const;
    WorldPlayer describe(const Player& player) const;
    void act(PlayerAction action, Player& player);
    void kill(Player& player);
    void expel(Player& player, DisconnectReason reason);

    /// Tells each player as much as this one may know
    /// @param about The player of the notice, if it is in the game
    /// @param otherwise For those who may not know what has been done
    void
    tell(WorldNotice notice, const Player* about = nullptr, const std::optional<WorldNotice>& otherwise = std::nullopt);

    Level& level;
    WorldAccess& access;
    WorldHost& host;
    SavedGuests guests;
    Actor actor;
};
