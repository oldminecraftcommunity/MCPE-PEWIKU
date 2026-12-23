#ifndef NET_MINECRAFT_WORLD_INVENTORY__ContainerMenu_H__
#define NET_MINECRAFT_WORLD_INVENTORY__ContainerMenu_H__

//package net.minecraft.world.inventory;

#include "BaseContainerMenu.h"
#include <vector>

class Container;
class ItemInstance;

class ContainerMenu : public BaseContainerMenu
{
    using super = BaseContainerMenu;

public:
    ContainerMenu(Container* container, int tileEntityId = -1);

    ~ContainerMenu() override = default;

    void onOpened() override;
    void onClosed() override;

    void setSlot(int slot, ItemInstance* item) override;
    std::vector<ItemInstance> getItems() override;

    bool tileEntityDestroyedIsInvalid(int tileEntityId) override;

    Container* container;

protected:
    int tileEntityId;
};

#endif /*NET_MINECRAFT_WORLD_INVENTORY__ContainerMenu_H__*/
