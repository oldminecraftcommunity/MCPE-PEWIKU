#ifndef NET_MINECRAFT_WORLD_ENTITY_AI_GOAL__PanicGoal_H__
#define NET_MINECRAFT_WORLD_ENTITY_AI_GOAL__PanicGoal_H__

//package net.minecraft.world.entity.ai.goal;

#include "Goal.h"
#include "../../../phys/Vec3.h"

class PathfinderMob;

// Runs off somewhere near when hurt by a mob or burning
class PanicGoal : public Goal
{
public:
    PanicGoal(PathfinderMob* mob, float speedModifier);

    bool canUse() override;
    bool canContinueToUse() override;
    void start() override;

private:
    PathfinderMob* mob;
    float speedModifier;
    Vec3 wanted;
};

#endif /*NET_MINECRAFT_WORLD_ENTITY_AI_GOAL__PanicGoal_H__*/
