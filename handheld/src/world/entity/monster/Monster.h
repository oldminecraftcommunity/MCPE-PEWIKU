#ifndef NET_MINECRAFT_WORLD_ENTITY_MONSTER__Monster_H__
#define NET_MINECRAFT_WORLD_ENTITY_MONSTER__Monster_H__

//package net.minecraft.world.entity.monster;

#include "../PathfinderMob.h"
#include "../ai/SavedTarget.h"

class Level;
class Entity;

class Monster: public PathfinderMob
{
	typedef PathfinderMob super;
public:
	// Monsters spawn at this raw brightness or darker
	static const int MaxSpawnBrightness = 8;

	Monster(Level* level);

	void aiStep();
	void tick();

	bool canSpawn();
	// Spawned on the surface at night: counted there and removed by day
	void setNightly();
	bool isSurfaceMob();
	bool shouldDespawn();

	int getCreatureBaseType() const;

	// A new target replaces the saved one
	void setTarget(Mob* mob);
	bool doHurtTarget(Entity* target);
	int getAttackDamage(Entity* target);
	// NULL for an empty hand; an item that is no weapon adds nothing
	int getDamageWith(ItemInstance* item);

	float getWalkTargetValue(int x, int y, int z);

	void addAdditonalSaveData(CompoundTag* entityTag);
	void readAdditionalSaveData(CompoundTag* tag);

protected:
	// For the undead: catches fire under the open sky by day, unless it wears a helmet
	void burnInDaylight();
	virtual void leavePeacefulLevel();
	bool givesLoot();

	int attackDamage;

private:
	int fireCheckTick;
	bool nightly;
	SavedTarget savedTarget;
};

#endif /*NET_MINECRAFT_WORLD_ENTITY_MONSTER__Monster_H__*/
