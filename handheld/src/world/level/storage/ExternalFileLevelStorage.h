#ifndef NET_MINECRAFT_WORLD_LEVEL_STORAGE__ExternalFileLevelStorage_H__
#define NET_MINECRAFT_WORLD_LEVEL_STORAGE__ExternalFileLevelStorage_H__

//package net.minecraft.world.level.storage;

#include <vector>
#include <list>
#include <memory>

#include <raknet/RakNetTime.h>

#include "LevelStorage.h"
#include "PlayerStorage.h"
#include "../chunk/storage/ChunkStorage.h"

class Player;
class Dimension;
class RegionFile;

struct UnsavedLevelChunk {
    int pos;
    RakNet::TimeMS addedToList;
    LevelChunk* chunk;
};

using UnsavedChunkList = std::list<UnsavedLevelChunk>;

/*public*/
class ExternalFileLevelStorage : public LevelStorage, public ChunkStorage
//public PlayerIO
{
public:
    ExternalFileLevelStorage(const std::string& levelId, const std::string& fullPath);
    std::string getFolder() const override { return levelPath; }
    ~ExternalFileLevelStorage() override;

    LevelData* prepareLevel(Level* level) override;

    //throws LevelConflictException
    void checkSession() {}

    ChunkStorage* createChunkStorage(Dimension* dimension) override { return this; }

    void saveLevelData(LevelData& levelData, std::vector<Player*>* players) override;
    void savePlayer(Player& player) override {
        if (!isReadOnly) guests.save(player);
    }
    bool loadPlayer(Player& player) override { return guests.load(player); }

    void closeAll() override {}

    static bool readLevelData(const std::string& directory, LevelData& dest);
    static bool readPlayerData(const std::string& filename, LevelData& dest);
    static bool writeLevelData(const std::string& datFileName, LevelData& dest, const std::vector<Player*>* players);
    static void saveLevelData(const std::string& directory, LevelData& levelData, std::vector<Player*>* players);

    int savePendingUnsavedChunks(int maxCount);

    //
    // ChunkStorage methods
    //
    LevelChunk* load(Level* level, int x, int z) override;
    void save(Level* level, LevelChunk* levelChunk) override;
    // @note, loadEntities and saveEntities dont use second parameter
    void loadEntities(Level* level, LevelChunk* levelChunk) override;
    void saveEntities(Level* level, LevelChunk* levelChunk) override;
    void saveGame(Level* level) override;
    void saveAll(Level* level, std::vector<LevelChunk*>& levelChunks) override;

    void tick() override;
    void flush() override {}

private:
    bool openRegionFile();

    std::string levelId;
    std::string levelPath;
    PlayerStorage guests;
    LevelData* loadedLevelData = nullptr;
    std::unique_ptr<RegionFile> regionFile;
    // The chunks of a saved world could not be read, and those of the generator must not replace them
    bool isReadOnly = false;
    RegionFile* entitiesFile = nullptr;

    Level* level = nullptr;
    int tickCount = 0;
    int loadedStorageVersion;
    UnsavedChunkList unsavedChunkList;
    int lastSavedEntitiesTick = -999999;
};

#endif /*NET_MINECRAFT_WORLD_LEVEL_STORAGE__ExternalFileLevelStorage_H__*/
