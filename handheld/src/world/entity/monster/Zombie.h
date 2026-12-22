#ifndef NET_MINECRAFT_WORLD_ENTITY_MONSTER__Zombie_H__
#define NET_MINECRAFT_WORLD_ENTITY_MONSTER__Zombie_H__

//package net.minecraft.world.entity.monster;

#include "HumanoidMonster.h"
#include <string>

class Level;

class Zombie: public HumanoidMonster
{
	typedef HumanoidMonster super;
public:
	Zombie(Level* level);

	int getMaxHealth();
	int getEntityTypeId() const;

	void aiStep();

	bool isBaby();
	void setBaby(bool baby);
	// A few spawn as babies, and some of those ride a chicken
	void finalizeMobSpawn();

	void addAdditonalSaveData(CompoundTag* entityTag);
	void readAdditionalSaveData(CompoundTag* tag);

protected:
	// For zombies that choose their targets their own way
	Zombie(Level* level, bool addTargetGoals);

	int getArmorValue();
	// A few hold an iron sword or shovel
	void determineStartingGear();

	// A baby gives as much as an adult
	bool givesLoot();
	void dropDeathLoot();

	const char* getAmbientSound();
	std::string getHurtSound();
	std::string getDeathSound();

private:
	static const int DATA_BABY_ID = 12;

	void addGoals();
	void addTargetGoals();
	void rideChicken();
};

#endif /*NET_MINECRAFT_WORLD_ENTITY_MONSTER__Zombie_H__*/
