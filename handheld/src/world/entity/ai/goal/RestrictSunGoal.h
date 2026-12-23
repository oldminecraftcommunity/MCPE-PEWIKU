#ifndef NET_MINECRAFT_WORLD_ENTITY_AI_GOAL__RestrictSunGoal_H__
#define NET_MINECRAFT_WORLD_ENTITY_AI_GOAL__RestrictSunGoal_H__

//package net.minecraft.world.entity.ai.goal;

#include "Goal.h"

class PathfinderMob;

// By day, ends every path before the open sky
class RestrictSunGoal : public Goal
{
public:
    RestrictSunGoal(PathfinderMob* mob);

    bool canUse() override;
    void start() override;
    void stop() override;

private:
    PathfinderMob* mob;
};

#endif /*NET_MINECRAFT_WORLD_ENTITY_AI_GOAL__RestrictSunGoal_H__*/
