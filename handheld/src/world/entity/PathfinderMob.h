#ifndef NET_MINECRAFT_WORLD_ENTITY__PathfinderMob_H__
#define NET_MINECRAFT_WORLD_ENTITY__PathfinderMob_H__

//package net.minecraft.world.entity;

#include "Mob.h"
#include "../level/TilePos.h"

class Level;

// A mob run by goals that walks by paths
class PathfinderMob : public Mob
{
    using super = Mob;

public:
    PathfinderMob(Level* level);
    ~PathfinderMob() override;

    bool canSpawn() override;

    // How much the mob likes to walk to a tile; RandomPos picks the best
    virtual float getWalkTargetValue(int x, int y, int z);
    int getNoActionTime();

    // A home area the mob keeps to; it has none unless given one
    void restrictTo(const TilePos& center, float radius);
    void clearRestriction();
    bool hasRestriction() const;
    bool isWithinRestriction();
    bool isWithinRestriction(const TilePos& pos) const;
    const TilePos& getRestrictCenter() const;
    float getRestrictRadius() const;

protected:
    bool useNewAi() override;

private:
    TilePos restrictCenter;
    float restrictRadius;
};

#endif /*NET_MINECRAFT_WORLD_ENTITY__PathfinderMob_H__*/
