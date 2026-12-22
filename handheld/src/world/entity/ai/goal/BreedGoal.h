#ifndef NET_MINECRAFT_WORLD_ENTITY_AI_GOAL__BreedGoal_H__
#define NET_MINECRAFT_WORLD_ENTITY_AI_GOAL__BreedGoal_H__

//package net.minecraft.world.entity.ai.goal;

#include "Goal.h"

class Animal;

// An animal in love walks to a partner in love and, after a while next to it, they have a baby
class BreedGoal: public Goal
{
public:
	BreedGoal(Animal* animal, float speedModifier);

	bool canUse();
	bool canContinueToUse();
	void stop();
	void tick();

private:
	Animal* getPartner();
	void breed(Animal& partner);

	Animal* animal;
	float speedModifier;
	int partnerId;
	int loveTime;
};

#endif /*NET_MINECRAFT_WORLD_ENTITY_AI_GOAL__BreedGoal_H__*/
