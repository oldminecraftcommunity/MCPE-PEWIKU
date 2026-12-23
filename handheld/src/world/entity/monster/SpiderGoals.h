#ifndef NET_MINECRAFT_WORLD_ENTITY_MONSTER__SpiderGoals_H__
#define NET_MINECRAFT_WORLD_ENTITY_MONSTER__SpiderGoals_H__

//package net.minecraft.world.entity.monster;

#include "../ai/goal/MeleeAttackGoal.h"
#include "../ai/goal/target/NearestAttackableTargetGoal.h"

class Spider;

// Bites from farther than its size gives; in light it now and then loses interest
class SpiderAttackGoal : public MeleeAttackGoal
{
    using super = MeleeAttackGoal;

public:
    SpiderAttackGoal(Spider* spider);

    bool canContinueToUse() override;

protected:
    float getAttackReachSqr(Mob* target) override;
};

// Looks for a player only in the dark
class SpiderTargetGoal : public NearestAttackableTargetGoal
{
    using super = NearestAttackableTargetGoal;

public:
    SpiderTargetGoal(Spider* spider);

    bool canUse() override;
};

#endif /*NET_MINECRAFT_WORLD_ENTITY_MONSTER__SpiderGoals_H__*/
