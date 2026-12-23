#ifndef NET_MINECRAFT_WORLD_ENTITY_AI_GOAL__RandomLookAroundGoal_H__
#define NET_MINECRAFT_WORLD_ENTITY_AI_GOAL__RandomLookAroundGoal_H__

//package net.minecraft.world.entity.ai.goal;

#include "Goal.h"

class Mob;

// Now and then stops and looks aside
class RandomLookAroundGoal : public Goal
{
public:
    RandomLookAroundGoal(Mob* mob);

    bool canUse() override;
    bool canContinueToUse() override;
    void start() override;
    void tick() override;

private:
    Mob* mob;
    float relX, relZ;
    int lookTime;
};

#endif /*NET_MINECRAFT_WORLD_ENTITY_AI_GOAL__RandomLookAroundGoal_H__*/
