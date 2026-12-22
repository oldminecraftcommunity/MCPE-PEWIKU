#ifndef NET_MINECRAFT_WORLD_ENTITY_AI_GOAL__MeleeAttackGoal_H__
#define NET_MINECRAFT_WORLD_ENTITY_AI_GOAL__MeleeAttackGoal_H__

//package net.minecraft.world.entity.ai.goal;

#include <memory>

#include "Goal.h"
#include "../../../level/pathfinder/Path.h"

class Mob;
class PathfinderMob;

// Runs at the target and hits it once a second when close, the first time after a second
class MeleeAttackGoal: public Goal
{
public:
	// A tracking mob chases the target even unseen and keeps on after its path ends
	MeleeAttackGoal(PathfinderMob* mob, float speedModifier, bool trackTarget);

	bool canUse();
	bool canContinueToUse();
	void start();
	void stop();
	void tick();

protected:
	virtual float getAttackReachSqr(Mob* target);

	PathfinderMob* mob;

private:
	void updatePath(Mob* target, float distSqr);
	void attack(Mob* target, float distSqr);

	float speedModifier;
	bool trackTarget;
	int attackTime;
	int timeToRecalcPath;
	float targetX, targetY, targetZ;
	std::unique_ptr<Path> path;
};

#endif /*NET_MINECRAFT_WORLD_ENTITY_AI_GOAL__MeleeAttackGoal_H__*/
