#ifndef NET_MINECRAFT_WORLD_LEVEL__MobSpawner_H__
#define NET_MINECRAFT_WORLD_LEVEL__MobSpawner_H__

//package net.minecraft.world.level;

class Mob;
class Level;
class Biome;
class Player;
class Random;
class MobCategory;
class MobPopulation;
class TilePos;

// Natural spawning as in 0.11 (MobFactory there)
class MobSpawner
{
public:
    static constexpr int TickInterval = 20;

    // Spawns mobs around a random player, on the surface and on cave floors,
    // and may remove a mob further away
    static void tick(Level* level, bool spawnEnemies, bool spawnFriendlies);

    // Animals placed in a newly generated chunk
    static void
    postProcessSpawnMobs(Level* level, Biome* biome, int xo, int zo, int cellWidth, int cellHeight, Random* random);

    static bool addMob(Level* level, Mob* mob, float x, float y, float z, float yRot, float xRot, bool force);
    static void makeBabyMob(Mob* mob, float probability);

private:
    static void spawnCluster(
        Level* level, const Player& player, const MobPopulation& population, const TilePos& floor, bool surface
    );
    static void despawnOne(Level* level, const Player& player);

    static TilePos getRingPos(Level* level, const Player& player, float minDist, float maxDist);
    static bool isSpawnPositionOk(const MobCategory& category, Level* level, int x, int y, int z);
    static void addNewMob(Level* level, Mob* mob);
};

#endif /*NET_MINECRAFT_WORLD_LEVEL__MobSpawner_H__*/
