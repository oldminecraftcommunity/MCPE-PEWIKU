#ifndef NET_MINECRAFT_WORLD_ENTITY_PROJECTILE__Arrow_H__
#define NET_MINECRAFT_WORLD_ENTITY_PROJECTILE__Arrow_H__

//package net.minecraft.world.entity.projectile;

#include "../Entity.h"

class Level;
class Mob;
class CompoundTag;

class Arrow : public Entity
{
    using super = Entity;
    // base damage, multiplied with velocity
    static constexpr float ARROW_BASE_DAMAGE = 2.0f;

public:
    Arrow(Level* level);
    Arrow(Level* level, float x, float y, float z);
    Arrow(Level* level, Mob* mob, float power);

    void _init();

    void shoot(float xd, float yd, float zd, float pow, float uncertainty);

    void lerpMotion(float xd, float yd, float zd) override;

    void tick() override;

    int getEntityTypeId() const override;

    void addAdditonalSaveData(CompoundTag& tag) override;
    void readAdditionalSaveData(const CompoundTag& tag) override;

    void playerTouch(Player* player) override;

    float getShadowHeightOffs() override;

    int getAuxData() override;
    int getOwnerId() const override { return ownerId; }
    bool isInGround() const { return inGround; }

public:
    bool playerArrow;
    int shakeTime;
    int ownerId;
    bool critArrow;

private:
    Entity* findHitEntity(const Vec3& from, const Vec3& to);
    bool passesFire(const Vec3& from, const Vec3& to);
    void bounceOff();

    int xTile;
    int yTile;
    int zTile;
    int lastTile;
    int lastData;
    bool inGround;
    int life;
    int flightTime;
};

#endif /*NET_MINECRAFT_WORLD_ENTITY_PROJECTILE__Arrow_H__*/
