#ifndef NET_MINECRAFT_WORLD_INVENTORY__InventoryMenu_H__
#define NET_MINECRAFT_WORLD_INVENTORY__InventoryMenu_H__

//package net.minecraft.world.inventory;

#include "BaseContainerMenu.h"

class Player;

// The inventory of a player without the hotbar. The packets about it have a fixed container id.
class InventoryMenu : public BaseContainerMenu
{
    using super = BaseContainerMenu;

public:
    static constexpr int CONTAINER_ID = 0;

    explicit InventoryMenu(Player& player);

    ItemList getItems() override;
    void setSlot(int slot, ItemInstance* item) override;

    bool tileEntityDestroyedIsInvalid(int tileEntityId) override { return false; }

private:
    Player& player;
};

#endif /*NET_MINECRAFT_WORLD_INVENTORY__InventoryMenu_H__*/
