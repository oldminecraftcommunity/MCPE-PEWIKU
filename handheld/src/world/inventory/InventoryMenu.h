#ifndef NET_MINECRAFT_WORLD_INVENTORY__InventoryMenu_H__
#define NET_MINECRAFT_WORLD_INVENTORY__InventoryMenu_H__

//package net.minecraft.world.inventory;

#include "BaseContainerMenu.h"

class Player;

// The inventory of a player without the hotbar. The packets about it have a fixed container id.
class InventoryMenu: public BaseContainerMenu
{
	typedef BaseContainerMenu super;
public:
	static const int CONTAINER_ID = 0;

	explicit InventoryMenu(Player& player);

	virtual ItemList getItems();
	virtual void setSlot(int slot, ItemInstance* item);

	virtual bool tileEntityDestroyedIsInvalid(int tileEntityId) { return false; }
private:
	Player& player;
};

#endif /*NET_MINECRAFT_WORLD_INVENTORY__InventoryMenu_H__*/
