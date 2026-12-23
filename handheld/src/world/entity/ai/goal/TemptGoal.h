#ifndef NET_MINECRAFT_WORLD_ENTITY_AI_GOAL__TemptGoal_H__
#define NET_MINECRAFT_WORLD_ENTITY_AI_GOAL__TemptGoal_H__

//package net.minecraft.world.entity.ai.goal;

#include "Goal.h"

class Animal;
class Player;

// Follows a player who holds its food: the same food it breeds with
class TemptGoal : public Goal
{
public:
    TemptGoal(Animal* animal, float speedModifier);

    bool canUse() override;
    bool canContinueToUse() override;
    void start() override;
    void stop() override;
    void tick() override;

private:
    Player* getTempter();

    Animal* animal;
    float speedModifier;
    int tempterId;
    int calmDown;
    int timeToRecalcPath;
    bool oldAvoidWater;
};

#endif /*NET_MINECRAFT_WORLD_ENTITY_AI_GOAL__TemptGoal_H__*/
