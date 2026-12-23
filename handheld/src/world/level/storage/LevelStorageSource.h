#ifndef NET_MINECRAFT_WORLD_LEVEL_STORAGE__LevelStorageSource_H__
#define NET_MINECRAFT_WORLD_LEVEL_STORAGE__LevelStorageSource_H__

//package net.minecraft.world.level.storage;

#include <cstdint>
#include <string>
#include <vector>

class ProgressListener;
class LevelData;
class LevelStorage;

struct LevelSummary {
    std::string id;
    std::string name;
    int64_t lastPlayed;
    int gameType;
    unsigned int sizeOnDisk;

    bool operator<(const LevelSummary& rhs) const { return lastPlayed > rhs.lastPlayed; }
};
using LevelSummaryList = std::vector<LevelSummary>;

class LevelStorageSource
{
public:
    // The copy of the world of a server. Each copy of the game has its own, see ClientId
    static std::string getTempLevelId(int copyNumber);
    static bool isTempLevelId(const std::string& levelId);

    virtual ~LevelStorageSource() = default;

    virtual std::string getName() = 0;
    virtual void getLevelList(LevelSummaryList& dest) {};

    // False when there is no such level
    virtual bool getLevelData(const std::string& levelId, LevelData& dest) { return false; }
    virtual void setLevelData(const std::string& levelId, LevelData& data) {}
    virtual LevelStorage* selectLevel(const std::string& levelId, bool createPlayerDir) = 0;
    /**
     * Tests if a levelId can be used to store a level. For example, a levelId
     * can't be called COM1 on Windows systems, because that is a reserved file
     * handle.
     * <p>
     * Also, a new levelId may not overwrite an existing one.
     * 
     * @param levelId
     * @return
     */
    virtual bool isNewLevelIdAcceptable(const std::string& levelId) = 0;
    std::string createUniqueLevelId(const std::string& levelName);

    // See LevelStorage::getFolder
    virtual std::string getLevelFolder(const std::string& levelId) { return ""; }

    virtual void clearAll() = 0;
    virtual void deleteLevel(const std::string& levelId) = 0;
    virtual void renameLevel(const std::string& levelId, const std::string& newLevelName) = 0;

    virtual bool isConvertible(const std::string& levelId) = 0;
    virtual bool requiresConversion(const std::string& levelId) = 0;
    virtual bool convertLevel(const std::string& levelId, ProgressListener* progress) = 0;

    virtual void storeToCache(LevelData* data, const std::string& levelId) {}
    virtual void loadFromCache(LevelData* data, const std::string& levelId) {}
    virtual void clearCache() {}
};

#endif /*NET_MINECRAFT_WORLD_LEVEL_STORAGE__LevelStorageSource_H__*/
