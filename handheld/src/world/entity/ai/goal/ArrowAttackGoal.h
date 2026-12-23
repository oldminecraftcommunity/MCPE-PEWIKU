#ifndef NET_MINECRAFT_WORLD_ENTITY_AI_GOAL__ArrowAttackGoal_H__
#define NET_MINECRAFT_WORLD_ENTITY_AI_GOAL__ArrowAttackGoal_H__

//package net.minecraft.world.entity.ai.goal;

#include "Goal.h"

class HumanoidMonster;

// Walks up to within 10 tiles of the target, stops once it has seen it for a second,
// and shoots an arrow every `attackInterval` ticks while it sees it
class ArrowAttackGoal : public Goal
{
public:
    ArrowAttackGoal(HumanoidMonster* mob, float speedModifier, int attackInterval);

    bool canUse() override;
    bool canContinueToUse() override;
    void stop() override;
    void tick() override;

private:
    HumanoidMonster* mob;
    float speedModifier;
    int attackInterval;
    int attackTime;
    int seeTime;
};

#endif /*NET_MINECRAFT_WORLD_ENTITY_AI_GOAL__ArrowAttackGoal_H__*/
