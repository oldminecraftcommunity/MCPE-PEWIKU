#ifndef NET_MINECRAFT_WORLD_ENTITY_PROJECTILE__Throwable_H__
#define NET_MINECRAFT_WORLD_ENTITY_PROJECTILE__Throwable_H__

//package net.minecraft.world.entity->projectile;

class Level;
class Mob;
class Player;
class CompoundTag;

#include "../Entity.h"

class HitResult;

/*abstract*/
class Throwable : public Entity
{
    using super = Entity;

public:
    Throwable(Level* level);
    Throwable(Level* level, Mob* mob);
    Throwable(Level* level, float x, float y, float z);

    void shoot(const Vec3& v, float pow, float uncertainty);
    void shoot(float xd, float yd, float zd, float pow, float uncertainty);

    void tick() override;
    void lerpMotion(float xd, float yd, float zd) override;

    void addAdditonalSaveData(CompoundTag& tag) override;
    void readAdditionalSaveData(const CompoundTag& tag) override;

    bool shouldRenderAtSqrDistance(float distance) override;

    float getShadowHeightOffs() override;

    int getAuxData() override;
    int getOwnerId() const override { return ownerId; }

protected:
    virtual float getThrowPower();
    virtual float getThrowUpAngleOffset();

    virtual float getGravity();

    virtual void onHit(const HitResult& res) = 0;
    // Does no damage, but the entity knows who threw it
    void bump(Entity* entity);

private:
    void _init();

public:
    int shakeTime;

protected:
    bool inGround;
    int ownerId;

private:
    int life;
    int flightTime;
    int xTile;
    int yTile;
    int zTile;
    int lastTile;
};

#endif /*NET_MINECRAFT_WORLD_ENTITY_PROJECTILE__Throwable_H__*/
