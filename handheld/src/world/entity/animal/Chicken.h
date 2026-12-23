#ifndef NET_MINECRAFT_WORLD_ENTITY_ANIMAL__Chicken_H__
#define NET_MINECRAFT_WORLD_ENTITY_ANIMAL__Chicken_H__

//package net.minecraft.world.entity.animal;

#include "Animal.h"

class CompoundTag;
class Level;

class Chicken : public Animal
{
    using super = Animal;

public:
    Chicken(Level* level);

    int getEntityTypeId() const override;

    /*@Override*/
    int getMaxHealth() override;

    void aiStep() override;
    bool isFood(const ItemInstance* item) override;

    // A chicken that a baby zombie rides lays no eggs
    bool isChickenJockey() const;
    void setChickenJockey(bool jockey);
    void positionRider(Entity& rider) override;

    void addAdditonalSaveData(CompoundTag& tag) override;
    void readAdditionalSaveData(const CompoundTag& tag) override;

protected:
    void causeFallDamage(float distance) override;

    const char* getAmbientSound() override;
    std::string getHurtSound() override;
    std::string getDeathSound() override;

    //@Override
    void dropDeathLoot(/*bool wasKilledByPlayer, int playerBonusLevel*/) override;

private:
    void updateFlap();
    void layEggs();
    void resetEggTime();

public:
    float flap;
    float flapSpeed;
    float oFlapSpeed, oFlap;
    float flapping;

private:
    int eggTime;
    bool chickenJockey;
};

#endif /*NET_MINECRAFT_WORLD_ENTITY_ANIMAL__Chicken_H__*/
