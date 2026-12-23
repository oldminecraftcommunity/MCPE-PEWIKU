#ifndef NET_MINECRAFT_WORLD_INVENTORY__FILLINGCONTAINER_H__
#define NET_MINECRAFT_WORLD_INVENTORY__FILLINGCONTAINER_H__

#include "../Container.h"
#include "../../nbt/Tag.h"

#include <vector>

class Player;

class FillingContainer : public Container
{
    using super = Container;

protected:
    using ItemList = std::vector<ItemInstance*>;

public:
    static constexpr int MAX_INVENTORY_STACK_SIZE = 254;

    FillingContainer(int numTotalSlots, int numLinkedSlots, int containerType, bool isCreative);
    ~FillingContainer() override;

    bool hasResource(int type) const;
    bool removeResource(int type);
    bool removeResource(const ItemInstance& item);
    int removeResource(const ItemInstance& item, bool requireExactAux);
    void swapSlots(int from, int to);

    virtual bool add(ItemInstance* item);

    void dropSlot(int slot, bool onlyClearContainer, bool randomly = false);
    void dropAll(bool onlyClearContainer);
    // @itodo: keep return by value?
    ItemInstance removeItem(int slot, int count) override;

    void clearSlot(int slot);
    void clearInventory();
    void clearInventoryWithDefault();

    ListTag save();
    void load(const ListTag& inventoryList);
    void replace(std::vector<ItemInstance> newItems, int count = -1);
    void replaceSlot(int slotId, ItemInstance* ins);

    void setItem(int slot, ItemInstance* item) override;
    ItemInstance* getItem(int slot) override;

    std::string getName() const override;
    int getContainerSize() const override;
    int getMaxStackSize() const override;

    void setContainerChanged();

    bool stillValid(Player* player) override;
    bool contains(ItemInstance* itemInstance) const;

    void startOpen() override {}
    void stopOpen() override {}

    virtual void doDrop(ItemInstance* item, bool randomly);

    int getSlot(int tileId, int data) const;
    int getNonEmptySlot(int tileId, int data) const;
    int getNumEmptySlots();
    int getNumLinkedSlots();

protected:
    // The list that keeps the slot. Changes the slot to the index in this list
    virtual const ItemList& getSlotList(int& slot) const { return items; }
    ItemInstance* const& itemAt(int slot) const {
        const ItemList& list = getSlotList(slot);
        return list[slot];
    }
    ItemInstance*& itemAt(int slot) {
        return const_cast<ItemInstance*&>(static_cast<const FillingContainer*>(this)->itemAt(slot));
    }

    int getSlot(int tileId) const;
    int getNonEmptySlot(int tileId) const;
    int getSlotWithRemainingSpace(const ItemInstance& item);
    int getFreeSlot() const;

    int addResource(const ItemInstance& itemInstance);
    int addItem(ItemInstance* item);

    void release(int slot);
    void fixBackwardCompabilityItem(ItemInstance& item);

private:
    // A creative container has its own items and keeps the loaded ones for the next save
    ListTag survivalItems;

public:
    //
    // Linked slots
    //
    bool linkSlot(int selectionSlot, int inventorySlot, bool propagate);
    bool linkEmptySlot(int inventorySlot);
    void unlinkSlot(int selectionSlot);
    ItemInstance* getLinked(int slot);
    void compressLinkedSlotList(int slot);

    struct LinkedSlot {
        LinkedSlot() : inventorySlot(-1) {}
        LinkedSlot(int slot) : inventorySlot(slot) {}

        int inventorySlot;
    };
    LinkedSlot* linkedSlots = nullptr;

    int numTotalSlots;
    const int numLinkedSlots;

protected:
    ItemList items;

    bool _isCreative;
};

#endif /*NET_MINECRAFT_WORLD_INVENTORY__FILLINGCONTAINER_H__*/
