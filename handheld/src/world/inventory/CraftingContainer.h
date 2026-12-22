#ifndef NET_MINECRAFT_WORLD_INVENTORY__None_H__
#define NET_MINECRAFT_WORLD_INVENTORY__None_H__

//package net.minecraft.world.inventory;

#include "../Container.h"
#include "../entity/player/Player.h"
#include "../item/ItemInstance.h"
//#include "AbstractContainerMenu.h"

class CraftingContainer: public Container
{
	typedef Container super;
public:
    CraftingContainer(/*AbstractContainerMenu* menu,*/ int w, int h)
	:	super(ContainerType::WORKBENCH),
		size(w * h),
		width(w)/*,
		menu(menu)*/
	{
        items = new ItemInstance[size];
    }

	~CraftingContainer() override {
		delete[] items;
	}

    ItemInstance* getItem(int slot) override {
        if (slot >= getContainerSize()) {
            return nullptr;
        }
        return &items[slot];
    }

    ItemInstance* getItem(int x, int y) {
        if (x < 0 || x >= width) {
            return nullptr;
        }
        int pos = x + y * width;
        return getItem(pos);
    }

	using Container::setItem;
	//@itodo
    void setItem(int slot, const ItemInstance& item) {
        items[slot] = item;
        //menu->slotsChanged(this);
    }

    ItemInstance removeItem(int slot, int count) override {
        if (!items[slot].isNull()) {
            if (items[slot].count <= count) {
                ItemInstance item = items[slot];
                items[slot] = ItemInstance();
                //menu->slotsChanged(this);
                return item;
            } else {
                ItemInstance i = items[slot].remove(count);
                if (items[slot].count == 0) items[slot] = ItemInstance();
                //menu->slotsChanged(this);
                return i;
            }
        }
        return ItemInstance();
    }

    int getContainerSize() const override {
        return size;
    }
    int getMaxStackSize() const override {
        return Container::LARGE_MAX_STACK_SIZE;
    }
    std::string getName() const override {
        return "Crafting";
    }

    void setContainerChanged() {}

    bool stillValid(Player* player) override {
        return true;
    }

    void startOpen() override {}
    void stopOpen() override {}

private:
    ItemInstance* items;
	int size;
    int width;
    //AbstractContainerMenu* menu;
};

#endif /*NET_MINECRAFT_WORLD_INVENTORY__None_H__*/
