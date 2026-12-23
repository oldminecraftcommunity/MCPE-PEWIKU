#ifndef NET_MINECRAFT_WORLD_ENTITY_AI_GOAL__EatTileGoal_H__
#define NET_MINECRAFT_WORLD_ENTITY_AI_GOAL__EatTileGoal_H__

//package net.minecraft.world.entity.ai.goal;

#include "Goal.h"

class Sheep;
class TilePos;

// Now and then a sheep stops, bows its head and eats the tall grass it stands in,
// or the grass under it; then its wool grows back
class EatTileGoal : public Goal
{
public:
    EatTileGoal(Sheep* sheep);

    bool canUse() override;
    bool canContinueToUse() override;
    void start() override;
    void stop() override;
    void tick() override;

    int getEatAnimationTick() const;

private:
    bool isTallGrass(const TilePos& pos);
    bool isGrass(const TilePos& pos);
    void eat(const TilePos& pos, int newTile);

    Sheep* sheep;
    int eatAnimationTick;
};

#endif /*NET_MINECRAFT_WORLD_ENTITY_AI_GOAL__EatTileGoal_H__*/
