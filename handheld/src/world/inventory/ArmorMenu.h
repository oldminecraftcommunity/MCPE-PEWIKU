#ifndef NET_MINECRAFT_WORLD_INVENTORY__ArmorMenu_H__
#define NET_MINECRAFT_WORLD_INVENTORY__ArmorMenu_H__

//package net.minecraft.world.inventory;

#include "BaseContainerMenu.h"

class Player;

// The armor that a player wears. The packets about it have a fixed container id.
class ArmorMenu : public BaseContainerMenu
{
    using super = BaseContainerMenu;

public:
    static constexpr int CONTAINER_ID = 120;

    explicit ArmorMenu(Player& player);

    ItemList getItems() override;
    void setSlot(int slot, ItemInstance* item) override;

    bool tileEntityDestroyedIsInvalid(int tileEntityId) override { return false; }

private:
    Player& player;
};

#endif /*NET_MINECRAFT_WORLD_INVENTORY__ArmorMenu_H__*/
