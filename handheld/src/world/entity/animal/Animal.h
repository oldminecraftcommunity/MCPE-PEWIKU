#ifndef NET_MINECRAFT_WORLD_ENTITY_ANIMAL__Animal_H__
#define NET_MINECRAFT_WORLD_ENTITY_ANIMAL__Animal_H__

//package net.minecraft.world.entity.animal;

#include <functional>

#include "../AgableMob.h"
#include "../Creature.h"

class Level;
class Entity;
class CompoundTag;
class ItemInstance;

// A farm animal: it follows a player holding its food, and fed it breeds
class Animal : public AgableMob, public Creature
{
    using super = AgableMob;

public:
    Animal(Level* level);

    bool canSpawn() override;
    int getAmbientSoundInterval() override;
    int getCreatureBaseType() const override;
    bool removeWhenFarAway() override;

    void aiStep() override;
    bool hurt(const DamageSource& source, int dmg) override;
    void handleEntityEvent(char id) override;
    // An adult fed its food falls in love
    bool interact(Player* player) override;

    // What tempts the animal and what it breeds with
    virtual bool isFood(const ItemInstance* item);
    bool isInLove();
    void setInLove();
    void resetLove();
    // Another animal of the same kind, both in love
    bool canMate(Animal* other);
    // A new baby of the same kind
    virtual Animal* getBreedOffspring(Animal* partner);
    // A burst of hearts, for the guests too
    void showLoveHearts();
    // The nearest live animal of the same kind in the box around, that accept takes
    Animal* findNearestOfKind(float xzRange, float yRange, const std::function<bool(Animal&)>& accept);

    void addAdditonalSaveData(CompoundTag& tag) override;
    void readAdditionalSaveData(const CompoundTag& tag) override;

protected:
    float getWalkTargetValue(int x, int y, int z) override;

    // The goals of every farm animal, in the order of 0.12;
    // a kind puts its own goals at the free priorities
    void addAnimalGoals(float panicSpeed, float temptSpeed, float strollSpeed);
    static constexpr int RiderGoalPriority = 1;
    static constexpr int GrazeGoalPriority = 6;

private:
    void spawnHearts(int count);

    // Counts down; a guest counts from the time it sees the love begin
    int inLove;
};

#endif /*NET_MINECRAFT_WORLD_ENTITY_ANIMAL__Animal_H__*/
