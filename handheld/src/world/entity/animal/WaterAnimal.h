#ifndef NET_MINECRAFT_WORLD_ENTITY_ANIMAL__WaterAnimal_H__
#define NET_MINECRAFT_WORLD_ENTITY_ANIMAL__WaterAnimal_H__

//package net.minecraft.world.entity.animal;

#include "../PathfinderMob.h"
#include "../Creature.h"

class Level;
class Player;
class CompoundTag;

/**
 * The purpose of this class is to offer a new base class for MobCategory.
 * {@link MobCategory}
 *
 * Note: Can't extend Animal because then water animals would prevent normal
 * animals to spawn, due to the spawn caps of MobCategory. This class is
 * otherwise similar to Animal
 *
 */
class WaterAnimal : public PathfinderMob, public Creature
{
    using super = PathfinderMob;

public:
    WaterAnimal(Level* level);

    /*@Override*/
    bool isWaterMob() override;

    void addAdditonalSaveData(CompoundTag& entityTag) override;
    void readAdditionalSaveData(const CompoundTag& tag) override;

    bool canSpawn() override;

    int getAmbientSoundInterval() override;
    int getCreatureBaseType() const override;

protected:
    bool removeWhenFarAway() override;

    /*@Override*/
    int getExperienceReward(Player* killedBy);
};

#endif /*NET_MINECRAFT_WORLD_ENTITY_ANIMAL__WaterAnimal_H__*/
