#ifndef NET_MINECRAFT_WORLD_ENTITY_AI_GOAL_TARGET__NearestAttackableTargetGoal_H__
#define NET_MINECRAFT_WORLD_ENTITY_AI_GOAL_TARGET__NearestAttackableTargetGoal_H__

//package net.minecraft.world.entity.ai.goal.target;

#include "TargetGoal.h"

class Player;

// Goes for the nearest player in range; with an interval, looks for one only now and then
class NearestAttackableTargetGoal : public TargetGoal
{
    using super = TargetGoal;

public:
    NearestAttackableTargetGoal(PathfinderMob* mob, int randomInterval, bool mustSee, bool mustReach = false);

    bool canUse() override;
    void start() override;

private:
    int randomInterval;
    int targetId;
};

#endif /*NET_MINECRAFT_WORLD_ENTITY_AI_GOAL_TARGET__NearestAttackableTargetGoal_H__*/
