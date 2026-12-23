#ifndef NET_MINECRAFT_WORLD_ENTITY_MONSTER__Spider_H__
#define NET_MINECRAFT_WORLD_ENTITY_MONSTER__Spider_H__

//package net.minecraft.world.entity.monster;

#include "Monster.h"
#include <string>

class Level;

class Spider : public Monster
{
    using super = Monster;
    using DataFlagIdType = SynchedEntityData::TypeChar;
    static constexpr int DATA_FLAGS_ID = 16;

public:
    Spider(Level* level);

    void tick() override;

    int getMaxHealth() override;
    int getEntityTypeId() const override;

    // Spiders climb walls as if they were ladders
    bool onLadder() override;
    void makeStuckInWeb() override;
    float getModelScale();

    bool isClimbing();
    void setClimbing(bool value);

    // Now and then a skeleton rides one that spawns out of the daylight
    void finalizeMobSpawn() override;

protected:
    void playStepSound(int xt, int yt, int zt, int t) override;

    const char* getAmbientSound() override;
    std::string getHurtSound() override;
    std::string getDeathSound() override;

    int getDeathLoot() override;
};

#endif /*NET_MINECRAFT_WORLD_ENTITY_MONSTER__Spider_H__*/
