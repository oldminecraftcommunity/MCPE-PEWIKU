#ifndef NET_MINECRAFT_WORLD_ENTITY_MONSTER__PigZombieGoals_H__
#define NET_MINECRAFT_WORLD_ENTITY_MONSTER__PigZombieGoals_H__

//package net.minecraft.world.entity.monster;

#include "../ai/goal/target/HurtByTargetGoal.h"

class PigZombie;

// Turns on a player who hurt it and calls the pig zombies around to join in
class PigZombieHurtByOtherGoal : public HurtByTargetGoal
{
    using super = HurtByTargetGoal;

public:
    PigZombieHurtByOtherGoal(PigZombie* pigZombie);

    bool canUse() override;

protected:
    void alertOther(Mob* other, Mob* attacker) override;
};

#endif /*NET_MINECRAFT_WORLD_ENTITY_MONSTER__PigZombieGoals_H__*/
