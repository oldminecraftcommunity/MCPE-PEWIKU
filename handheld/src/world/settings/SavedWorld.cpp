#include "SavedWorld.h"

#include "../level/storage/LevelStorageSource.h"

SavedWorld::SavedWorld(LevelStorageSource& worlds, const std::string& levelId, int usualDifficulty)
    : worlds(worlds), levelId(levelId), isLoaded(worlds.getLevelData(levelId, data)) {
    if (!data.hasDifficulty()) data.setDifficulty(usualDifficulty);
}

void SavedWorld::setName(const std::string& name) {
    data.setLevelName(name);
    changed();
}

void SavedWorld::changed() {
    if (isLoaded) worlds.setLevelData(levelId, data);
}
