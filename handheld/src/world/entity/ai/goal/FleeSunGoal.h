#ifndef NET_MINECRAFT_WORLD_ENTITY_AI_GOAL__FleeSunGoal_H__
#define NET_MINECRAFT_WORLD_ENTITY_AI_GOAL__FleeSunGoal_H__

//package net.minecraft.world.entity.ai.goal;

#include "Goal.h"
#include "../../../phys/Vec3.h"

class PathfinderMob;

// A mob burning under the open sky by day runs to a shaded spot nearby
class FleeSunGoal : public Goal
{
public:
    FleeSunGoal(PathfinderMob* mob, float speedModifier);

    bool canUse() override;
    bool canContinueToUse() override;
    void start() override;

private:
    bool findHidePos(Vec3& outPos);

    PathfinderMob* mob;
    float speedModifier;
    Vec3 wanted;
};

#endif /*NET_MINECRAFT_WORLD_ENTITY_AI_GOAL__FleeSunGoal_H__*/
