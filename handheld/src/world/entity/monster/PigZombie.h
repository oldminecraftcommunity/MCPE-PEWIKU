#ifndef NET_MINECRAFT_WORLD_ENTITY_MONSTER__PigZombie_H__
#define NET_MINECRAFT_WORLD_ENTITY_MONSTER__PigZombie_H__

//package net.minecraft.world.entity.monster;

#include "Zombie.h"

// Attacks players on sight; a hit on one rouses the pig zombies around
class PigZombie : public Zombie
{
    using super = Zombie;

public:
    PigZombie(Level* level);

    int getEntityTypeId() const override;

    void tick() override;
    bool canSpawn() override;
    bool hurt(const DamageSource& source, int dmg) override;
    bool interact(Player* player) override;

    // Turns on the attacker and soon squeals
    void alert(Mob* attacker);

protected:
    // Armour only: it holds its gold sword from birth
    void determineStartingGear() override;

    const char* getAmbientSound() override;
    std::string getHurtSound() override;
    std::string getDeathSound() override;

    void dropDeathLoot() override;
    int getDeathLoot() override;

private:
    int playAngrySoundIn;
};

#endif /*NET_MINECRAFT_WORLD_ENTITY_MONSTER__PigZombie_H__*/
