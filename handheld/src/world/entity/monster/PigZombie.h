#ifndef NET_MINECRAFT_WORLD_ENTITY_MONSTER__PigZombie_H__
#define NET_MINECRAFT_WORLD_ENTITY_MONSTER__PigZombie_H__

//package net.minecraft.world.entity.monster;

#include "Zombie.h"

// Attacks players on sight; a hit on one rouses the pig zombies around
class PigZombie: public Zombie
{
	typedef Zombie super;
public:
	PigZombie(Level* level);

	int getEntityTypeId() const;

	void tick();
	bool canSpawn();
	bool hurt(const DamageSource& source, int dmg);
	bool interact(Player* player);

	// Turns on the attacker and soon squeals
	void alert(Mob* attacker);

protected:
	// Armour only: it holds its gold sword from birth
	void determineStartingGear();

	const char* getAmbientSound();
	std::string getHurtSound();
	std::string getDeathSound();

	void dropDeathLoot();
	int getDeathLoot();

private:
	int playAngrySoundIn;
};

#endif /*NET_MINECRAFT_WORLD_ENTITY_MONSTER__PigZombie_H__*/
