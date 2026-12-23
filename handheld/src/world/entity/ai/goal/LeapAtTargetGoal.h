#ifndef NET_MINECRAFT_WORLD_ENTITY_AI_GOAL__LeapAtTargetGoal_H__
#define NET_MINECRAFT_WORLD_ENTITY_AI_GOAL__LeapAtTargetGoal_H__

//package net.minecraft.world.entity.ai.goal;

#include "Goal.h"

class Mob;

// Now and then jumps at a target two to four tiles away
class LeapAtTargetGoal : public Goal
{
public:
    LeapAtTargetGoal(Mob* mob, float yd, bool mustBeOnGround);

    bool canUse() override;
    bool canContinueToUse() override;
    void start() override;

private:
    Mob* mob;
    float yd;
    bool mustBeOnGround;
};

#endif /*NET_MINECRAFT_WORLD_ENTITY_AI_GOAL__LeapAtTargetGoal_H__*/
