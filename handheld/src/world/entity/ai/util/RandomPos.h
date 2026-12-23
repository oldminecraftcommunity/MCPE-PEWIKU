#ifndef NET_MINECRAFT_WORLD_ENTITY_AI_UTIL__RandomPos_H__
#define NET_MINECRAFT_WORLD_ENTITY_AI_UTIL__RandomPos_H__

//package net.minecraft.world.entity.ai.util;

#include "../../../phys/Vec3.h"

class PathfinderMob;
class TilePos;

// Picks a spot on the ground near the mob, the one it likes best of ten tries
class RandomPos
{
public:
    static bool getPos(Vec3& outPos, PathfinderMob* mob, int xzDist, int yDist);
    static bool getPosTowards(Vec3& outPos, PathfinderMob* mob, int xzDist, int yDist, const Vec3& towardsPos);
    static bool getPosAvoid(Vec3& outPos, PathfinderMob* mob, int xzDist, int yDist, const Vec3& avoidPos);

private:
    static bool generateRandomPos(Vec3& outPos, PathfinderMob* mob, int xzDist, int yDist, const Vec3* dir);
    static bool snapToGround(TilePos& pos, PathfinderMob* mob, int yDist);
};

#endif /*NET_MINECRAFT_WORLD_ENTITY_AI_UTIL__RandomPos_H__*/
