#pragma once

#include <optional>
#include <string>
#include <vector>

#include "../../server/access/WorldAccess.h"
#include "../level/storage/LevelData.h"
#include "../level/storage/PlayerStorage.h"
#include "LevelDataSettings.h"
#include "WorldPlayers.h"

class LevelStorageSource;

// A world that is not open. Every change is saved at once
class SavedWorld : public LevelDataSettings, public WorldPlayers
{
public:
    /// @param usualDifficulty Of worlds that have none yet: Options::difficulty
    SavedWorld(LevelStorageSource& worlds, const std::string& levelId, int usualDifficulty);

    /// False when there is no such world
    bool canEdit() const override { return isLoaded; }
    void setName(const std::string& name);
    long getSeed() const { return data.getSeed(); }

    bool canEditEntry() const override { return isLoaded; }
    bool hasPassword(HostPassword password) const override;
    void setPassword(HostPassword password, const std::string& text) override;
    /// Once a tick: saves a new password when its mark is ready
    void tick() { access.passwords.update(); }

    std::vector<WorldPlayer> getPlayers() const override { return getLoadedPlayers(); }
    int getMaxPlayers() const override { return 0; }
    std::vector<BannedPlayer> getBans() const override;
    bool canBan() const override { return isLoaded; }
    bool can(PlayerAction action, const WorldPlayer& player) const override;
    void act(PlayerAction action, int id) override;
    bool canSetGameType(const WorldPlayer& player) const override { return isLoaded; }
    void setPlayerGameType(int id, int gameType) override;
    void ban(const std::string& name) override;
    void unban(const std::string& name) override;

protected:
    LevelData& getData() override { return data; }
    void changed() override;

private:
    // The host is a part of level.dat, guests have their characterId
    static constexpr int HostId = 0;

    std::vector<WorldPlayer>& getLoadedPlayers() const;
    WorldPlayer* find(int id);
    template <class Change> void changeTags(int id, Change change);

    LevelStorageSource& worlds;
    const std::string levelId;
    LevelData data;
    const bool isLoaded;
    WorldAccess access;
    PlayerStorage guests;
    // Read when a page asks for them
    mutable std::optional<std::vector<WorldPlayer>> players;
};
