#ifndef NET_MINECRAFT_WORLD_ENTITY__AgableMob_H__
#define NET_MINECRAFT_WORLD_ENTITY__AgableMob_H__

#include "PathfinderMob.h"

//package net.minecraft.world.entity;

// A mob that is born young and grows up
class AgableMob : public PathfinderMob
{
    using super = PathfinderMob;

public:
    AgableMob(Level* level);

    // Below zero while young, above zero while an adult rests after breeding.
    // A guest knows only the sign
    int getAge();
    void setAge(int age);
    bool isBaby() override;

    void aiStep() override;

    void addAdditonalSaveData(CompoundTag& tag) override;
    void readAdditionalSaveData(const CompoundTag& tag) override;

protected:
    bool getAgableFlag(int flag);
    void setAgableFlag(int flag, bool value);

    // Bits of the flags that the guests get
    static constexpr int DATAFLAG_ISBABY = 0;
    static constexpr int DATAFLAG_RESTING = 1;
    static constexpr int DATAFLAG_INLOVE = 2;

private:
    static constexpr int DATA_FLAGS_ID = 14;

    int age;
};

#endif /*NET_MINECRAFT_WORLD_ENTITY__AgableMob_H__*/
