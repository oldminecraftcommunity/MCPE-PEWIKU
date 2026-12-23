#ifndef NET_MINECRAFT_WORLD_LEVEL_STORAGE__MemoryLevelStorage_H__
#define NET_MINECRAFT_WORLD_LEVEL_STORAGE__MemoryLevelStorage_H__

//package net.minecraft.world.level.storage;

#include <vector>

#include "LevelStorage.h"
#include "../chunk/storage/MemoryChunkStorage.h"

class Player;
class Dimension;

class MemoryLevelStorage : public LevelStorage //public PlayerIO
{
public:
    MemoryLevelStorage() : _storage(nullptr) {}

    ~MemoryLevelStorage() override { delete _storage; }

    LevelData* prepareLevel(Level* level) override { return nullptr; }

    void checkSession() //throws LevelConflictException
    {}

    ChunkStorage* createChunkStorage(Dimension* dimension) override {
        if (_storage) {
            LOGW(
                ">WARNING< Creating a MemoryChunkStorage over another (#{}). A memory leak will occur.\n",
                static_cast<const void*>(_storage)
            );
        }

        return _storage = new MemoryChunkStorage();
    }

    void saveLevelData(LevelData& levelData, std::vector<Player*>* players) override {}

    void closeAll() override {}

    void save(Player* player) {}
    void load(Player* player) {}

    /* CompoundTag loadPlayerDataTag(std::string playerName) {
        return nullptr;
    } */
    MemoryChunkStorage* _storage;
};

#endif /*NET_MINECRAFT_WORLD_LEVEL_STORAGE__MemoryLevelStorage_H__*/
