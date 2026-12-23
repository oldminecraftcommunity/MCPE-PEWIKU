#ifndef NET_MINECRAFT_WORLD_ENTITY_ANIMAL__Sheep_H__
#define NET_MINECRAFT_WORLD_ENTITY_ANIMAL__Sheep_H__

//package net.minecraft.world.entity.animal;

#include "Animal.h"

#include "../EntityEvent.h"
#include "../item/ItemEntity.h"
#include "../player/Player.h"
#include "../../item/ItemInstance.h"
#include "../../level/Level.h"
#include "../../../SharedConstants.h"
#include "../../../util/Mth.h"

#include "../../item/Item.h"

#include "../../../nbt/Tag.h"

class EatTileGoal;

class Sheep : public Animal
{
    using super = Animal;

    static constexpr int EAT_ANIMATION_TICKS = SharedConstants::TicksPerSecond * 2;
    static constexpr int DATA_WOOL_ID = 16;

public:
    static const float COLOR[][3];
    static const int NumColors;

    Sheep(Level* level);

    /*@Override*/
    int getMaxHealth() override;

    /*@Override*/
    void aiStep() override;

    //*@Override*/
    void handleEntityEvent(char id) override;

    float getHeadEatPositionScale(float a);
    float getHeadEatAngleScale(float a);

    /*@Override*/
    bool interact(Player* player) override;

    void newServerAiStep() override;
    void finalizeMobSpawn() override;
    Animal* getBreedOffspring(Animal* partner) override;
    // The sheep ate grass: its wool grows back, and a lamb grows up a minute sooner
    void ate();

    void addAdditonalSaveData(CompoundTag& tag) override;
    void readAdditionalSaveData(const CompoundTag& tag) override;

    int getColor() const;
    void setColor(int color);

    static int getSheepColor(Random* random);

    bool isSheared() const;
    void setSheared(bool value);

    int getEntityTypeId() const override;

protected:
    /*@Override*/
    void dropDeathLoot(/*bool wasKilledByPlayer, int playerBonusLevel*/) override;
    /*@Override*/
    int getDeathLoot() override;

    /*@Override*/
    void jumpFromGround() override;

    const char* getAmbientSound() override;
    std::string getHurtSound() override;
    std::string getDeathSound() override;

private:
    void shear();

    int eatAnimationTick;
    EatTileGoal* eatTileGoal;
};

#endif /*NET_MINECRAFT_WORLD_ENTITY_ANIMAL__Sheep_H__*/
