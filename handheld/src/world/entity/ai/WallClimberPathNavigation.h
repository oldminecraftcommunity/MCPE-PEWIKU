#ifndef NET_MINECRAFT_WORLD_ENTITY_AI__WallClimberPathNavigation_H__
#define NET_MINECRAFT_WORLD_ENTITY_AI__WallClimberPathNavigation_H__

//package net.minecraft.world.entity.ai;

#include "PathNavigation.h"
#include "../../level/TilePos.h"

// For a mob that climbs walls: with no path to the target, or at the end of one,
// it walks straight at the target and climbs whatever is in the way
class WallClimberPathNavigation : public PathNavigation
{
    using super = PathNavigation;

public:
    WallClimberPathNavigation(Mob* mob, Level* level);

    std::unique_ptr<Path> createPath(float x, float y, float z) override;
    std::unique_ptr<Path> createPath(Mob* target) override;
    bool moveTo(Mob* target, float speed) override;

    void tick() override;
    bool hasDestination() const override { return isSeeking; }

private:
    bool reachedDestination() const;

    TilePos destination;
    bool isSeeking;
};

#endif /*NET_MINECRAFT_WORLD_ENTITY_AI__WallClimberPathNavigation_H__*/
