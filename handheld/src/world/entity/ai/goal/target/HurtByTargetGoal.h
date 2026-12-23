#ifndef NET_MINECRAFT_WORLD_ENTITY_AI_GOAL_TARGET__HurtByTargetGoal_H__
#define NET_MINECRAFT_WORLD_ENTITY_AI_GOAL_TARGET__HurtByTargetGoal_H__

//package net.minecraft.world.entity.ai.goal.target;

#include "TargetGoal.h"

// Turns on whoever hurt the mob, and may call the same kind of mobs nearby to help
class HurtByTargetGoal : public TargetGoal
{
    using super = TargetGoal;

public:
    HurtByTargetGoal(PathfinderMob* mob, bool alertSameType);

    bool canUse() override;
    void start() override;

protected:
    // Turns a mob nearby on the attacker
    virtual void alertOther(Mob* other, Mob* attacker);

private:
    void alertOthers(Mob* attacker);

    bool alertSameType;
};

#endif /*NET_MINECRAFT_WORLD_ENTITY_AI_GOAL_TARGET__HurtByTargetGoal_H__*/
