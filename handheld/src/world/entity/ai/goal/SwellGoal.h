#ifndef NET_MINECRAFT_WORLD_ENTITY_AI_GOAL__SwellGoal_H__
#define NET_MINECRAFT_WORLD_ENTITY_AI_GOAL__SwellGoal_H__

//package net.minecraft.world.entity.ai.goal;

#include "Goal.h"

class Creeper;

// Stands and swells near a target it sees, and calms down when it loses it
class SwellGoal : public Goal
{
public:
    SwellGoal(Creeper* creeper);

    bool canUse() override;
    void start() override;
    void tick() override;

private:
    Creeper* creeper;
};

#endif /*NET_MINECRAFT_WORLD_ENTITY_AI_GOAL__SwellGoal_H__*/
