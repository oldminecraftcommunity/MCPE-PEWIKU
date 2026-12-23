#ifndef NET_MINECRAFT_WORLD_ENTITY_AI_GOAL__DoorInteractGoal_H__
#define NET_MINECRAFT_WORLD_ENTITY_AI_GOAL__DoorInteractGoal_H__

//package net.minecraft.world.entity.ai.goal;

#include "Goal.h"

class DoorTile;
class Mob;

// The shared part of door goals: finds a wooden door the mob bumps into on its path,
// and runs until the mob has passed it
class DoorInteractGoal : public Goal
{
public:
    DoorInteractGoal(Mob* mob);

    bool canUse() override;
    bool canContinueToUse() override;
    void start() override;
    void tick() override;

protected:
    Mob* mob;
    int doorX, doorY, doorZ;
    DoorTile* doorTile;

private:
    bool findDoorOnPath();
    DoorTile* getDoorTile(int x, int y, int z);

    bool passed;
    float doorOpenDirX, doorOpenDirZ;
};

#endif /*NET_MINECRAFT_WORLD_ENTITY_AI_GOAL__DoorInteractGoal_H__*/
