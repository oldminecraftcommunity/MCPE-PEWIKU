#ifndef NET_MINECRAFT_WORLD_LEVEL_STORAGE__LevelData_H__
#define NET_MINECRAFT_WORLD_LEVEL_STORAGE__LevelData_H__

//package net.minecraft.world.level.storage;

#include <optional>
#include <string>
#include <vector>
#include "PlayerData.h"
#include "../LevelSettings.h"
#include "../dimension/Dimension.h"
#include "../rules/WorldRules.h"

// sorry for RakNet dependency, but I really like using BitStream
#include <raknet/BitStream.h>
#include "../../../platform/time.h"
#include "../../../nbt/Tag.h"

class LevelData
{
public:
    // The sky of a world without days stands at noon, unless it was stopped at another time
    static constexpr int AlwaysDayTime = 5000;

    LevelData() = default;
    LevelData(const LevelSettings& settings, const std::string& levelName, int generatorVersion = -1);
    explicit LevelData(const CompoundTag& tag);

    void v1_write(RakNet::BitStream& bitStream);
    void v1_read(RakNet::BitStream& bitStream, int storageVersion);

    CompoundTag createTag() const;
    CompoundTag createTag(const std::vector<Player*>& players) const;

    void getTagData(const CompoundTag& tag);

    long getSeed() const;
    int getXSpawn() const;
    int getYSpawn() const;
    int getZSpawn() const;
    long getTime() const;
    long getSizeOnDisk() const;

    const std::optional<CompoundTag>& getLoadedPlayerTag() const;
    void setLoadedPlayerTo(Player* p);

    int getDimension();

    void setSeed(long seed);
    void setXSpawn(int xSpawn);
    void setYSpawn(int ySpawn);
    void setZSpawn(int zSpawn);
    void setSpawn(int xSpawn, int ySpawn, int zSpawn);

    void setTime(long time);
    void setSizeOnDisk(long sizeOnDisk);
    void setLoadedPlayerTag(std::optional<CompoundTag> playerTag);
    void setDimension(int dimension);

    std::string getLevelName() const;
    void setLevelName(const std::string& levelName);

    int getGeneratorVersion() const;
    void setGeneratorVersion(int version);

    int64_t getLastPlayed() const;
    void setLastPlayed(int64_t time);

    int getStorageVersion() const;
    void setStorageVersion(int version);
    int getGameType() const;
    void setGameType(int type);
    // Worlds of older versions have none
    bool hasDifficulty() const { return difficulty.has_value(); }
    int getDifficulty() const;
    void setDifficulty(int difficulty);
    // DayCycle is the stop time, the other rules are kept apart
    bool getRule(WorldRule rule) const;
    void setRule(WorldRule rule, bool isOn);
    WorldRules getRules() const;
    void setRules(const WorldRules& rules);
    void setNotices(const ChatNotices& notices) { rules.setNotices(notices); }
    bool getSpawnMobs() const;
    void setSpawnMobs(bool doSpawn);
    // The time of the day at which the sky stands still, -1 when it moves
    int getStopTime() const;
    void setStopTime(int time);

public:
    PlayerData playerData;
    int playerDataVersion = -1;
    std::string levelName;

private:
    CompoundTag createTagWith(std::optional<CompoundTag> playerTag) const;

    long seed = 0;
    int xSpawn = 128;
    int ySpawn = 64;
    int zSpawn = 128;
    long time = 0;
    int64_t lastPlayed = 0;
    long sizeOnDisk = 0;
    std::optional<CompoundTag> loadedPlayerTag;
    int dimension = Dimension::NORMAL;
    int gameType = GameType::Default;
    std::optional<int> difficulty;
    WorldRules rules;
    int storageVersion = 0;
    int stopTime = -1;
    //@note: This version is never written or loaded to disk. The only purpose
    //       is to use it in the level generator on server and clients.
    int generatorVersion = SharedConstants::GeneratorVersion;
};

#endif /*NET_MINECRAFT_WORLD_LEVEL_STORAGE__LevelData_H__*/
