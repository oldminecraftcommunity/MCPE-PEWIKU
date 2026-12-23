#ifndef NET_MINECRAFT_WORLD_ENTITY_MONSTER__Skeleton_H__
#define NET_MINECRAFT_WORLD_ENTITY_MONSTER__Skeleton_H__

//package net.minecraft.world.entity.monster;

#include "HumanoidMonster.h"
#include <string>

class Level;

class Skeleton : public HumanoidMonster
{
    using super = HumanoidMonster;

public:
    Skeleton(Level* level);

    int getMaxHealth() override;
    int getEntityTypeId() const override;

    void aiStep() override;

    float getRidingHeight() override;

protected:
    // A few hold a stone or iron sword instead of a bow
    void determineStartingGear() override;
    bool isBornArcher() const override { return true; }

    void playStepSound(int xt, int yt, int zt, int t) override;

    const char* getAmbientSound() override;
    std::string getHurtSound() override;
    std::string getDeathSound() override;

    int getDeathLoot() override;
    void dropDeathLoot() override;
};

#endif /*NET_MINECRAFT_WORLD_ENTITY_MONSTER__Skeleton_H__*/
