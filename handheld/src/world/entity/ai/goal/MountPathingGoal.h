#ifndef NET_MINECRAFT_WORLD_ENTITY_AI_GOAL__MountPathingGoal_H__
#define NET_MINECRAFT_WORLD_ENTITY_AI_GOAL__MountPathingGoal_H__

//package net.minecraft.world.entity.ai.goal;

#include "Goal.h"

class Mob;
class PathfinderMob;

// A mount carries its monster rider to the rider's target
class MountPathingGoal : public Goal
{
public:
    // A tracking mount follows the target even unseen and keeps on after its path ends
    MountPathingGoal(PathfinderMob* mount, float speedModifier, bool trackTarget);

    bool canUse() override;
    bool canContinueToUse() override;
    void start() override;
    void stop() override;
    void tick() override;

private:
    Mob* getRiderTarget();
    Mob* getTarget();
    void resetRecalcDelay();

    PathfinderMob* mount;
    float speedModifier;
    bool trackTarget;
    int targetId;
    int timeToRecalcPath;
};

#endif /*NET_MINECRAFT_WORLD_ENTITY_AI_GOAL__MountPathingGoal_H__*/
