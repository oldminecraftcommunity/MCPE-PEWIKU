#ifndef NET_MINECRAFT_WORLD_LEVEL__MobPopulation_H__
#define NET_MINECRAFT_WORLD_LEVEL__MobPopulation_H__

#include <map>

class Entity;
class Level;
class MobCategory;
class Random;

// The mobs around a player that the 0.11 spawn caps count: by category, and
// on the surface or underground
class MobPopulation
{
public:
    MobPopulation(Level* level, const Entity& player, bool spawnEnemies, bool spawnFriendlies);

    // Whether one more mob may spawn; less likely the closer the count is to the cap
    bool allows(const MobCategory& category, bool surface, Random& random) const;

    // Chunks are counted at these offsets from the player's chunk
    static bool isCountedChunk(int dx, int dz);
    static int getCountedChunks();

private:
    int getCount(const MobCategory& category, bool surface) const;

    std::map<const MobCategory*, int> _counts[2];
    bool _spawnEnemies;
    bool _spawnFriendlies;
};

#endif /*NET_MINECRAFT_WORLD_LEVEL__MobPopulation_H__*/
