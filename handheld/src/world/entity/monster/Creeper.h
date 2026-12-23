#ifndef NET_MINECRAFT_WORLD_ENTITY_MONSTER__Creeper_H__
#define NET_MINECRAFT_WORLD_ENTITY_MONSTER__Creeper_H__

//package net.minecraft.world.entity.monster;

#include "Monster.h"
#include <string>

class Creeper : public Monster
{
    using super = Monster;

public:
    Creeper(Level* level);

    int getMaxHealth() override;
    int getEntityTypeId() const override;

    void tick() override;

    float getSwelling(float a);
    bool isSwelling();
    // 1 swells towards the explosion, -1 calms down, as a killed one does
    int getSwellDir();
    void setSwellDir(int dir);

    // Flint and steel starts a swell that nothing stops
    bool interact(Player* player) override;
    bool isIgnited();

protected:
    int getDeathLoot() override;

    std::string getHurtSound() override;
    std::string getDeathSound() override;

private:
    // Host and guests both count the swell from the synced direction; the host explodes
    void updateSwell();

    int swell;
    int oldSwell;

    static constexpr int DATA_SWELL_DIR = 16;
    static constexpr int DATA_IGNITED = 20;
    static constexpr int MAX_SWELL = 30;
};

#endif /*NET_MINECRAFT_WORLD_ENTITY_MONSTER__Creeper_H__*/
