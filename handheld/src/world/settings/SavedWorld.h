#pragma once

#include <optional>
#include <string>
#include <vector>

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

    std::vector<WorldPlayer> getPlayers() const override { return getLoadedPlayers(); }
    int getMaxPlayers() const override { return 0; }
    bool canSetGameType(const WorldPlayer& player) const override { return isLoaded; }
    void setPlayerGameType(int id, int gameType) override;

protected:
    LevelData& getData() override { return data; }
    void changed() override;

private:
    // The host is a part of level.dat, guests have their clientId
    static constexpr int HostId = 0;

    std::vector<WorldPlayer>& getLoadedPlayers() const;
    WorldPlayer* find(int id);
    template <class Change> void changeTags(int id, Change change);

    LevelStorageSource& worlds;
    const std::string levelId;
    LevelData data;
    const bool isLoaded;
    PlayerStorage guests;
    // Read when a page asks for them
    mutable std::optional<std::vector<WorldPlayer>> players;
};
