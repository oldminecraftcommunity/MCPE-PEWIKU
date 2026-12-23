#ifndef NET_MINECRAFT_WORLD_ENTITY_MONSTER__Monster_H__
#define NET_MINECRAFT_WORLD_ENTITY_MONSTER__Monster_H__

//package net.minecraft.world.entity.monster;

#include "../PathfinderMob.h"
#include "../ai/SavedTarget.h"

class Level;
class Entity;

class Monster : public PathfinderMob
{
    using super = PathfinderMob;

public:
    // Monsters spawn at this raw brightness or darker
    static constexpr int MaxSpawnBrightness = 8;

    Monster(Level* level);

    void aiStep() override;
    void tick() override;

    bool canSpawn() override;
    // Spawned on the surface at night: counted there and removed by day
    void setNightly();
    bool isSurfaceMob() override;
    bool shouldDespawn() override;

    int getCreatureBaseType() const override;

    // A new target replaces the saved one
    void setTarget(Mob* mob) override;
    bool doHurtTarget(Entity* target) override;
    int getAttackDamage(Entity* target);
    // NULL for an empty hand; an item that is no weapon adds nothing
    int getDamageWith(ItemInstance* item);

    float getWalkTargetValue(int x, int y, int z) override;

    void addAdditonalSaveData(CompoundTag& entityTag) override;
    void readAdditionalSaveData(const CompoundTag& tag) override;

protected:
    // For the undead: catches fire under the open sky by day, unless it wears a helmet
    void burnInDaylight();
    virtual void leavePeacefulLevel();
    bool givesLoot() override;

    int attackDamage;

private:
    int fireCheckTick;
    bool nightly;
    SavedTarget savedTarget;
};

#endif /*NET_MINECRAFT_WORLD_ENTITY_MONSTER__Monster_H__*/
