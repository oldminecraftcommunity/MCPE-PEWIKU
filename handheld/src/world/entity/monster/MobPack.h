#ifndef NET_MINECRAFT_WORLD_ENTITY_MONSTER__MobPack_H__
#define NET_MINECRAFT_WORLD_ENTITY_MONSTER__MobPack_H__

#include "../../item/ItemInstance.h"

class CompoundTag;
class Random;

// What a monster carries besides its armour: the stack in its hand and three more
class MobPack
{
public:
    static constexpr int Size = 4;
    static constexpr int NoSlot = -1;

    struct Slot {
        Slot() : isLoot(false) {}

        ItemInstance item;
        // Picked up, not with the monster since it spawned
        bool isLoot;
    };

    MobPack();

    Slot& operator[](int slot) { return slots[slot]; }

    // NULL when the hand is empty
    ItemInstance* getHeld();
    void hold(int slot) { heldSlot = slot; }
    // In place of the item in hand
    void replaceHeld(const ItemInstance& item, bool isLoot);

    // Onto a stack of the same item with room for all of it, or else into a free slot
    bool add(const ItemInstance& item, bool isLoot);
    // The least worn of such items, or NULL
    ItemInstance* find(int itemId);
    // Any that has an item
    int getRandomSlot(Random& random) const;

    void save(CompoundTag& tag) const;
    void load(const CompoundTag& tag);

private:
    Slot slots[Size];
    int heldSlot;
};

#endif /*NET_MINECRAFT_WORLD_ENTITY_MONSTER__MobPack_H__*/
