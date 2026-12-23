#ifndef NET_MINECRAFT_WORLD_LEVEL_STORAGE__ExternalFileLevelStorageSource_H__
#define NET_MINECRAFT_WORLD_LEVEL_STORAGE__ExternalFileLevelStorageSource_H__

//package net.minecraft.world.level.storage;

#include "LevelStorageSource.h"
#include "MemoryLevelStorage.h"

class ProgressListener;

class ExternalFileLevelStorageSource : public LevelStorageSource
{
public:
    ExternalFileLevelStorageSource(const std::string& externalPath, const std::string& temporaryFilesPath);

    std::string getName() override;
    void getLevelList(LevelSummaryList& dest) override;

    LevelStorage* selectLevel(const std::string& levelId, bool createPlayerDir) override;
    bool getLevelData(const std::string& levelId, LevelData& dest) override;
    void setLevelData(const std::string& levelId, LevelData& data) override;

    bool isNewLevelIdAcceptable(const std::string& levelId) override;

    std::string getLevelFolder(const std::string& levelId) override;
    void clearAll() override {}
    void deleteLevel(const std::string& levelId) override;
    void renameLevel(const std::string& levelId, const std::string& newLevelName) override;

    bool isConvertible(const std::string& levelId) override { return false; }
    bool requiresConversion(const std::string& levelId) override { return false; }
    bool convertLevel(const std::string& levelId, ProgressListener* progress) override { return false; }

    void storeToCache(LevelData* data, const std::string& levelId) override;
    void loadFromCache(LevelData* data, const std::string& levelId) override;
    void clearCache() override;

private:
    void addLevelSummaryIfExists(LevelSummaryList& dest, const char* dirName);
    bool hasTempDirectory() { return _hasTempDirectory; }

    std::string basePath;
    std::string tmpBasePath;
    std::string cachePath;
    bool _hasTempDirectory;
};

#endif /*NET_MINECRAFT_WORLD_LEVEL_STORAGE__ExternalFileLevelStorageSource_H__*/
