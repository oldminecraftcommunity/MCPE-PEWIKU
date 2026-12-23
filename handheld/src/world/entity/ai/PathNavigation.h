#ifndef NET_MINECRAFT_WORLD_ENTITY_AI__PathNavigation_H__
#define NET_MINECRAFT_WORLD_ENTITY_AI__PathNavigation_H__

//package net.minecraft.world.entity.ai;

#include <memory>

#include "../../level/pathfinder/Path.h"
#include "../../level/pathfinder/PathFinder.h"
#include "../../phys/Vec3.h"

class Entity;
class Level;
class Mob;

// Leads a mob along a path through its MoveControl
class PathNavigation
{
public:
    PathNavigation(Mob* mob, Level* level);
    virtual ~PathNavigation();

    void setSpeed(float speed);
    float getMaxDistance() const;

    void setAvoidWater(bool avoidWater);
    bool getAvoidWater() const;
    void setCanOpenDoors(bool canOpenDoors);
    bool canOpenDoors() const;
    void setCanPassDoors(bool canPassDoors);
    void setCanFloat(bool canFloat);
    void setAvoidSun(bool avoidSun);

    virtual std::unique_ptr<Path> createPath(float x, float y, float z);
    virtual std::unique_ptr<Path> createPath(Mob* target);

    bool moveTo(float x, float y, float z, float speed);
    virtual bool moveTo(Mob* target, float speed);
    bool moveTo(std::unique_ptr<Path> newPath, float speed);

    Path* getPath();
    bool isDone() const;
    virtual bool hasDestination() const { return !isDone(); }
    void stop();

    virtual void tick();

protected:
    bool canUpdatePath() const;
    void followPath();

    Mob* mob;
    Level* level;
    std::unique_ptr<Path> path;
    float speed;

private:
    void updatePath();
    void trimPathFromSun();
    Vec3 getTempMobPos() const;
    int getSurfaceY() const;
    bool isInLiquid() const;

    bool canMoveDirectly(const Vec3& startPos, const Vec3& stopPos, int sx, int sy, int sz);
    bool canWalkOn(int x, int y, int z, int sx, int sy, int sz, const Vec3& startPos, float goalDirX, float goalDirZ);
    bool canWalkAbove(
        int startX, int startY, int startZ, int sx, int sy, int sz, const Vec3& startPos, float goalDirX, float goalDirZ
    );

    PathOptions options;
    bool avoidSun;
    int tickCount;
    int lastStuckCheck;
    Vec3 lastStuckCheckPos;
};

#endif /*NET_MINECRAFT_WORLD_ENTITY_AI__PathNavigation_H__*/
