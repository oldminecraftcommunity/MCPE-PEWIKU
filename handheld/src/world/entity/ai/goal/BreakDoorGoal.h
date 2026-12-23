#ifndef NET_MINECRAFT_WORLD_ENTITY_AI_GOAL__BreakDoorGoal_H__
#define NET_MINECRAFT_WORLD_ENTITY_AI_GOAL__BreakDoorGoal_H__

//package net.minecraft.world.entity.ai.goal;

#include "DoorInteractGoal.h"

// Bangs on a closed wooden door in the way; on hard difficulty breaks it after 12 seconds
class BreakDoorGoal : public DoorInteractGoal
{
    using super = DoorInteractGoal;

public:
    BreakDoorGoal(Mob* mob);

    bool canUse() override;
    bool canContinueToUse() override;
    void start() override;
    void tick() override;

private:
    void breakDoor();
    void doorEvent(int type, int data);

    int breakTime;
};

#endif /*NET_MINECRAFT_WORLD_ENTITY_AI_GOAL__BreakDoorGoal_H__*/
