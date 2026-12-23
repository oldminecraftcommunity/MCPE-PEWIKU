#ifndef NET_MINECRAFT_WORLD_ENTITY_MONSTER__HumanoidMonster_H__
#define NET_MINECRAFT_WORLD_ENTITY_MONSTER__HumanoidMonster_H__

#include "Monster.h"
#include "MobPack.h"
#include "../../item/ItemInstance.h"

// A monster of a player's shape: it spawns with gear, wears armour, picks up loot
// and fights with the best weapon it has
class HumanoidMonster : public Monster
{
    using super = Monster;

public:
    HumanoidMonster(Level* level);

    void tick() override;
    void aiStep() override;
    void die(Entity* source) override;
    void finalizeMobSpawn() override;

    ItemInstance* getCarriedItem() override;
    // A weapon wears with each hit
    bool doHurtTarget(Entity* target) override;

    bool fightsWithBow();
    void shootAt(Mob* target);

    void addAdditonalSaveData(CompoundTag& entityTag) override;
    void readAdditionalSaveData(const CompoundTag& tag) override;

protected:
    // The gear of a new mob; in 0.12 each of them rolls for armour
    virtual void determineStartingGear();
    void rollArmor();
    void setStartingWeapon(const ItemInstance& weapon);
    // How many times likelier than on hard a mob is to spawn with armour or a weapon
    int getGearLuck() const;

    // Needs no arrows, and gives a bow up only for a weapon of twice the damage
    virtual bool isBornArcher() const { return false; }

    void leavePeacefulLevel() override;

private:
    static constexpr int DATA_CARRIED_ITEM_ID = 18;
    // The first of one for each slot of armour
    static constexpr int DATA_ARMOR_ID = 19;

    void pickUpLoot();
    // Wears better armour and stows the rest; a full pack gives up its least useful item for a more useful one
    bool take(ItemInstance& item);
    // How much more damage it gives than bare hands: 0 for junk. bow: the one to shoot with, or NULL;
    // it counts without arrows too, other bows are junk, and so are arrows when there is none
    int getUsefulness(ItemInstance& item, const ItemInstance* bow);
    bool wearIfBetter(const ItemInstance& item);

    // The best weapon; without one a random item, which shows what the mob has picked up
    void chooseHeldItem();
    // The damage of a hit or of an arrow
    int getWeaponValue(ItemInstance& item);
    // 0 without arrows
    int getBowValue();
    int getShotValue() const;

    // All of the loot, and at a chance each thing it spawned with
    void dropGear(bool withStartingGear);
    // wear: at random, from none to all but broken
    void dropItem(const ItemInstance& item, bool wear);

    void writeGearData();
    void readGearData();

    MobPack pack;
    bool armorIsLoot[NUM_ARMOR];
};

#endif /*NET_MINECRAFT_WORLD_ENTITY_MONSTER__HumanoidMonster_H__*/
