#ifndef NET_MINECRAFT_WORLD_ENTITY_MONSTER__Skeleton_H__
#define NET_MINECRAFT_WORLD_ENTITY_MONSTER__Skeleton_H__

//package net.minecraft.world.entity.monster;

#include "HumanoidMonster.h"
#include <string>

class Level;

class Skeleton: public HumanoidMonster
{
	typedef HumanoidMonster super;
public:
	Skeleton(Level* level);

	int getMaxHealth();
	int getEntityTypeId() const;

	void aiStep();
	void rideTick();

	float getRidingHeight();

protected:
	// A few hold a stone or iron sword instead of a bow
	void determineStartingGear();
	bool isBornArcher() const { return true; }

	void playStepSound(int xt, int yt, int zt, int t);

	const char* getAmbientSound();
	std::string getHurtSound();
	std::string getDeathSound();

	int getDeathLoot();
	void dropDeathLoot();
};

#endif /*NET_MINECRAFT_WORLD_ENTITY_MONSTER__Skeleton_H__*/
