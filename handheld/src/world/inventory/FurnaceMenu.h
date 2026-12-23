#ifndef NET_MINECRAFT_WORLD_INVENTORY__FurnaceMenu_H__
#define NET_MINECRAFT_WORLD_INVENTORY__FurnaceMenu_H__

//package net.minecraft.world.inventory;

#include "BaseContainerMenu.h"
#include <vector>

class FurnaceTileEntity;
class ItemInstance;

class FurnaceMenu : public BaseContainerMenu
{
    using super = BaseContainerMenu;

public:
    FurnaceMenu(FurnaceTileEntity* furnace);

    ~FurnaceMenu() override = default;

    void setSlot(int slot, ItemInstance* item) override;
    void setData(int id, int value) override;
    std::vector<ItemInstance> getItems() override;

    void broadcastChanges() override;
    void setListener(IContainerListener* listener) override;

    bool tileEntityDestroyedIsInvalid(int tileEntityId) override;

    FurnaceTileEntity* furnace;

    int furnaceTileEntityId;

private:
    int lastTickCount;
    int lastLitTime;
    int lastLitDuration;
};

#endif /*NET_MINECRAFT_WORLD_INVENTORY__FurnaceMenu_H__*/
