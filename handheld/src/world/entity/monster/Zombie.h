#ifndef NET_MINECRAFT_WORLD_ENTITY_MONSTER__Zombie_H__
#define NET_MINECRAFT_WORLD_ENTITY_MONSTER__Zombie_H__

//package net.minecraft.world.entity.monster;

#include "HumanoidMonster.h"
#include <string>

class Level;

class Zombie : public HumanoidMonster
{
    using super = HumanoidMonster;

public:
    Zombie(Level* level);

    int getMaxHealth() override;
    int getEntityTypeId() const override;

    void aiStep() override;

    bool isBaby() override;
    void setBaby(bool baby);
    // A few spawn as babies, and some of those ride a chicken
    void finalizeMobSpawn() override;

    void addAdditonalSaveData(CompoundTag& entityTag) override;
    void readAdditionalSaveData(const CompoundTag& tag) override;

protected:
    // For zombies that choose their targets their own way
    Zombie(Level* level, bool addTargetGoals);

    int getArmorValue() override;
    // A few hold an iron sword or shovel
    void determineStartingGear() override;

    // A baby gives as much as an adult
    bool givesLoot() override;
    void dropDeathLoot() override;

    const char* getAmbientSound() override;
    std::string getHurtSound() override;
    std::string getDeathSound() override;

private:
    static constexpr int DATA_BABY_ID = 12;

    void addGoals();
    void addTargetGoals();
    void rideChicken();
};

#endif /*NET_MINECRAFT_WORLD_ENTITY_MONSTER__Zombie_H__*/
