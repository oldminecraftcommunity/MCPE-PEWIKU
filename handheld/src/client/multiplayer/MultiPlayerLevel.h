#ifndef NET_MINECRAFT_CLIENT_MULTIPLAYER__MultiPlayerLevel_H__
#define NET_MINECRAFT_CLIENT_MULTIPLAYER__MultiPlayerLevel_H__

#include "../../world/level/Level.h"
#include "../../world/level/chunk/ChunkSource.h"
#include "../../world/level/dimension/Dimension.h"
//#include "../../world/level/storage/MockedLevelStorage.h"

class MultiPlayerLevel : public Level
{
    using super = Level;

public:
    MultiPlayerLevel(
        LevelStorage* levelStorage, const std::string& levelName, const LevelSettings& settings, int levelVersion
    )
        : super(levelStorage, levelName, settings, levelVersion) {
        //super(new MockedLevelStorage(), "MpServer", Dimension.getNew(dimension), levelSettings);
        //setSpawnPos(new Pos(8, 64, 8));
        //this.savedDataStorage = connection.savedDataStorage;
    }

    void tick() override {
        if (adventureSettings.doTickTime) {
            setTime(getTime() + 1);
        }
        updateSkyDarken();
    }

    //@todo
    //void setChunkVisible(int x, int z, bool visible) {
    //    if (visible) chunkCache.create(x, z);
    //    else chunkCache.drop(x, z);
    //    if (!visible) {
    //        this->setTilesDirty(x * 16, 0, z * 16, x * 16 + 15, depth, z * 16 + 15);
    //    }
    //}

protected:
    /*@Override*/
    ChunkSource* createChunkSource() override {
        //chunkCache = /*new*/ MultiPlayerChunkCache(this);
        //return chunkCache;
        return nullptr;
    }

    //     void tickWeather() {
    //         if (dimension.hasCeiling) return;
    //
    //         if (lightningTime > 0) {
    //             lightningTime--;
    //         }
    //
    //         oRainLevel = rainLevel;
    //         if (levelData.isRaining()) {
    //             rainLevel += 0.01;
    //         } else {
    //             rainLevel -= 0.01;
    //         }
    //         if (rainLevel < 0) rainLevel = 0;
    //         if (rainLevel > 1) rainLevel = 1;
    //
    //         oThunderLevel = thunderLevel;
    //         if (levelData.isThundering()) {
    //             thunderLevel += 0.01;
    //         } else {
    //             thunderLevel -= 0.01;
    //         }
    //         if (thunderLevel < 0) thunderLevel = 0;
    //         if (thunderLevel > 1) thunderLevel = 1;
    //     }
};

#endif /*NET_MINECRAFT_CLIENT_MULTIPLAYER__MultiPlayerLevel_H__*/
