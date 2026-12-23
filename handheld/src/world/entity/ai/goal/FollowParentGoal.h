#ifndef NET_MINECRAFT_WORLD_ENTITY_AI_GOAL__FollowParentGoal_H__
#define NET_MINECRAFT_WORLD_ENTITY_AI_GOAL__FollowParentGoal_H__

//package net.minecraft.world.entity.ai.goal;

#include "Goal.h"

class Animal;

// A young animal keeps near the nearest grown one of its kind.
// It takes no controls, so it shares the navigation with the other goals, as in 0.12
class FollowParentGoal : public Goal
{
public:
    FollowParentGoal(Animal* animal, float speedModifier);

    bool canUse() override;
    bool canContinueToUse() override;
    void start() override;
    void stop() override;
    void tick() override;

private:
    Animal* getParent();

    Animal* animal;
    float speedModifier;
    int parentId;
    int timeToRecalcPath;
};

#endif /*NET_MINECRAFT_WORLD_ENTITY_AI_GOAL__FollowParentGoal_H__*/
