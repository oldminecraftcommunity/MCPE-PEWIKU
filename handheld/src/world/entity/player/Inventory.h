#ifndef NET_MINECRAFT_WORLD_ENTITY_PLAYER__JInventory_H__
#define NET_MINECRAFT_WORLD_ENTITY_PLAYER__JInventory_H__

//package net.minecraft.world.entity.player;

#include "../../inventory/FillingContainer.h"
#include <vector>

class Tile;
class Entity;
class Player;
class ListTag;
class CompoundTag;

class Inventory : public FillingContainer
{
    using super = FillingContainer;

public:
    static constexpr int SurvivalSize = 36;
    static constexpr int INVENTORY_SIZE_DEMO = 27;
    static constexpr int MAX_SELECTION_SIZE = 9; // Including "More..." right now for Android.
    static constexpr int POP_TIME_DURATION = 5;
    static constexpr int NO_SLOT = -1;

    Inventory(Player* player, bool creativeMode);
    ~Inventory() override;

    void clearInventoryWithDefault();
    // The survival items stay aside while the inventory is creative
    void setCreative(bool isCreative);
    // The survival items, also when they are aside
    void clearItems();
    //
    // Selection slots
    //
    void selectSlot(int slot);
    ItemInstance* getSelected();

    static int getSelectionSize();
    // Special for this "selection based" inventory
    bool moveToSelectionSlot(int selectionSlot, int inventorySlot, bool propagate);
    bool moveToSelectedSlot(int inventorySlot, bool propagate);
    bool moveToEmptySelectionSlot(int inventorySlot);
    // If the item is in the hotbar already, the two slots swap
    void moveToHotbar(int hotbarSlot, int inventorySlot);

    // The inventory slots of the hotbar, NO_SLOT for an empty place
    std::vector<int> getHotbar() const;
    void setHotbar(const std::vector<int>& inventorySlots);
    // Selects the place of an inventory slot in the hotbar, an empty place for an empty slot
    void selectInventorySlot(int inventorySlot);

    using FillingContainer::removeItem;
    bool removeItem(const ItemInstance* samePtr);

    void doDrop(ItemInstance* item, bool randomly) override;
    bool stillValid(Player* player) override;
    bool add(ItemInstance* item) override;

    int getAttackDamage(Entity* entity);
    float getDestroySpeed(Tile* tile);
    bool canDestroy(Tile* tile);

private:
    void setupDefault();
    void addCreativeItems();
    void addTestItems();

public:
    //ItemList armor;

    int selected = 0;
    Player* player;
};

#endif /*NET_MINECRAFT_WORLD_ENTITY_PLAYER__JInventory_H__*/
