#ifndef NET_MINECRAFT_WORLD_PHYS__HitResult_H__
#define NET_MINECRAFT_WORLD_PHYS__HitResult_H__

//package net.minecraft.world.phys;

#include "Vec3.h"
class Entity;
class Level;

enum HitResultType { TILE, ENTITY, NO_HIT };

class HitResult
{
public:
    HitResult() = default;
    HitResult(int x, int y, int z, int f, const Vec3& pos);
    HitResult(Entity* entity);

    float distanceTo(Entity* entity) const;

    bool isHit() const { return type != NO_HIT; }

    /// The entity that was hit, null if it has left the level since
    Entity* getEntity(Level& level) const;

    HitResultType type = NO_HIT;
    int x = 0, y = 0, z = 0, f = 0;
    Vec3 pos;
    int entityId = 0;
    bool indirectHit = false; // when targeting the block we're standing on, without actually looking at it
};

#endif /*NET_MINECRAFT_WORLD_PHYS__HitResult_H__*/
