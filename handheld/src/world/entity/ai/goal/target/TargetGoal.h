#ifndef NET_MINECRAFT_WORLD_ENTITY_AI_GOAL_TARGET__TargetGoal_H__
#define NET_MINECRAFT_WORLD_ENTITY_AI_GOAL_TARGET__TargetGoal_H__

//package net.minecraft.world.entity.ai.goal.target;

#include "../Goal.h"

class Mob;
class PathfinderMob;

// The shared part of goals that choose what a mob attacks: it keeps the target
// while it lives, stays in range and, for a mob that must see it, is not hidden too long
class TargetGoal : public Goal
{
public:
    TargetGoal(PathfinderMob* mob, bool mustSee, bool mustReach = false);

    bool canContinueToUse() override;
    void start() override;
    void stop() override;

    // Whether `target` is something `mob` may attack at all
    static bool canAttack(Mob* mob, Mob* target, bool allowInvulnerable, bool mustSee);

protected:
    // Also checks the home area, and the path for a mob that must reach the target
    bool canAttack(Mob* target, bool allowInvulnerable);

    PathfinderMob* mob;
    bool mustSee;

private:
    enum ReachCache { ReachUnknown, ReachCanReach, ReachCantReach };

    bool canReach(Mob* target);

    bool mustReach;
    ReachCache reachCache;
    int reachCacheTime;
    int unseenTicks;
};

#endif /*NET_MINECRAFT_WORLD_ENTITY_AI_GOAL_TARGET__TargetGoal_H__*/
