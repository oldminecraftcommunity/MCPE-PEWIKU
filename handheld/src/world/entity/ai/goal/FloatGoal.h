#ifndef NET_MINECRAFT_WORLD_ENTITY_AI_GOAL__FloatGoal_H__
#define NET_MINECRAFT_WORLD_ENTITY_AI_GOAL__FloatGoal_H__

//package net.minecraft.world.entity.ai.goal;

#include "Goal.h"

class Mob;

// Swims up in water and lava
class FloatGoal : public Goal
{
public:
    FloatGoal(Mob* mob);

    bool canUse() override;
    void tick() override;

private:
    Mob* mob;
};

#endif /*NET_MINECRAFT_WORLD_ENTITY_AI_GOAL__FloatGoal_H__*/
