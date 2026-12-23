#ifndef NET_MINECRAFT_WORLD_ENTITY_AI_GOAL__MoveTowardsRestrictionGoal_H__
#define NET_MINECRAFT_WORLD_ENTITY_AI_GOAL__MoveTowardsRestrictionGoal_H__

//package net.minecraft.world.entity.ai.goal;

#include "Goal.h"
#include "../../../phys/Vec3.h"

class PathfinderMob;

// Walks back towards the home area of a mob that left it
class MoveTowardsRestrictionGoal : public Goal
{
public:
    MoveTowardsRestrictionGoal(PathfinderMob* mob, float speedModifier);

    bool canUse() override;
    bool canContinueToUse() override;
    void start() override;

private:
    PathfinderMob* mob;
    float speedModifier;
    Vec3 wanted;
};

#endif /*NET_MINECRAFT_WORLD_ENTITY_AI_GOAL__MoveTowardsRestrictionGoal_H__*/
