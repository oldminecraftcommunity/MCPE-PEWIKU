#pragma once

#include <string>

#include "../level/storage/LevelData.h"
#include "LevelDataSettings.h"

class LevelStorageSource;

// A world that is not open. Every change is saved at once
class SavedWorld : public LevelDataSettings
{
public:
    /// @param usualDifficulty Of worlds that have none yet: Options::difficulty
    SavedWorld(LevelStorageSource& worlds, const std::string& levelId, int usualDifficulty);

    /// False when there is no such world
    bool canEdit() const override { return isLoaded; }
    void setName(const std::string& name);
    long getSeed() const { return data.getSeed(); }

protected:
    LevelData& getData() override { return data; }
    void changed() override;

private:
    LevelStorageSource& worlds;
    const std::string levelId;
    LevelData data;
    const bool isLoaded;
};
