#ifndef NET_MINECRAFT_WORLD_ENTITY_AI_GOAL__LookAtPlayerGoal_H__
#define NET_MINECRAFT_WORLD_ENTITY_AI_GOAL__LookAtPlayerGoal_H__

//package net.minecraft.world.entity.ai.goal;

#include "Goal.h"

class Mob;

// Now and then looks at a player nearby for a few seconds
class LookAtPlayerGoal : public Goal
{
public:
    LookAtPlayerGoal(Mob* mob, float lookDistance, float probability);

    bool canUse() override;
    bool canContinueToUse() override;
    void start() override;
    void stop() override;
    void tick() override;

private:
    Mob* mob;
    float lookDistance;
    float probability;
    int lookAtId;
    int lookTime;
};

#endif /*NET_MINECRAFT_WORLD_ENTITY_AI_GOAL__LookAtPlayerGoal_H__*/
