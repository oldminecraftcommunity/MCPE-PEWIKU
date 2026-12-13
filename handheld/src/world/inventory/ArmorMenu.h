#ifndef NET_MINECRAFT_WORLD_INVENTORY__ArmorMenu_H__
#define NET_MINECRAFT_WORLD_INVENTORY__ArmorMenu_H__

//package net.minecraft.world.inventory;

#include "BaseContainerMenu.h"

class Player;

// The armor that a player wears. The packets about it have a fixed container id.
class ArmorMenu: public BaseContainerMenu
{
	typedef BaseContainerMenu super;
public:
	static const int CONTAINER_ID = 120;

	explicit ArmorMenu(Player& player);

	virtual ItemList getItems();
	virtual void setSlot(int slot, ItemInstance* item);

	virtual bool tileEntityDestroyedIsInvalid(int tileEntityId) { return false; }
private:
	Player& player;
};

#endif /*NET_MINECRAFT_WORLD_INVENTORY__ArmorMenu_H__*/
