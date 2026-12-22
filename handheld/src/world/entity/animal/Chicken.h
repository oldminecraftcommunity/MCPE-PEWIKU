#ifndef NET_MINECRAFT_WORLD_ENTITY_ANIMAL__Chicken_H__
#define NET_MINECRAFT_WORLD_ENTITY_ANIMAL__Chicken_H__

//package net.minecraft.world.entity.animal;

#include "Animal.h"

class CompoundTag;
class Level;

class Chicken: public Animal
{
    typedef Animal super;
public:
    Chicken(Level* level);

	int getEntityTypeId() const;

    /*@Override*/
    int getMaxHealth();

    void aiStep();
	bool isFood(const ItemInstance* item);

	// A chicken that a baby zombie rides lays no eggs
	bool isChickenJockey() const;
	void setChickenJockey(bool jockey);
	void positionRider(Entity& rider);

    void addAdditonalSaveData(CompoundTag* tag);
    void readAdditionalSaveData(CompoundTag* tag);
protected:
    void causeFallDamage(float distance);

    const char* getAmbientSound();
    std::string getHurtSound();
    std::string getDeathSound();

    //@Override
    void dropDeathLoot(/*bool wasKilledByPlayer, int playerBonusLevel*/);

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
