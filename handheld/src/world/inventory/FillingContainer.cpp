#include "FillingContainer.h"
#include "../level/tile/TreeTile.h"
#include "../item/crafting/Recipe.h"
#include "../../util/Mth.h"
#include "../../nbt/Tag.h"
#include "../level/tile/StoneSlabTile.h"

#define MAGIX_VAL 255
#define MAX_SLOTS 96

FillingContainer::FillingContainer(int numTotalSlots, int numLinkedSlots, int containerType, bool isCreative)
    : super(containerType), numTotalSlots(numTotalSlots), numLinkedSlots(numLinkedSlots), _isCreative(isCreative) {
    if (numLinkedSlots > 0) linkedSlots = new LinkedSlot[numLinkedSlots];

    items.resize(numTotalSlots);
}

FillingContainer::~FillingContainer() {
    clearInventory();

    if (numLinkedSlots > 0) delete[] linkedSlots;
}

void FillingContainer::clearInventory() {
    for (int i = 0; i < numLinkedSlots; ++i) {
        linkedSlots[i] = LinkedSlot(i);
    }

    //@todo: i = MAX_ -> get() transforms count=255-ptrs to real
    for (unsigned int i = numLinkedSlots; i < items.size(); i++) {
        release(i);
    }

    items.resize(numTotalSlots);
}

bool FillingContainer::removeResource(int type) {
    if (_isCreative) return true;

    int slot = getSlot(type);
    if (slot < 0) return false;
    if (--itemAt(slot)->count <= 0) release(slot);

    return true;
}

bool FillingContainer::removeResource(const ItemInstance& item) {
    return removeResource(item, false) == 0;
}

int FillingContainer::removeResource(const ItemInstance& item, bool requireExactAux) {
    if (_isCreative) return 0;

    int count = item.count;
    while (count > 0) {
        // If any AUX value, remove any with that id
        int slot = -1;
        if (!requireExactAux && (Recipe::isAnyAuxValue(&item) || item.getAuxValue() == Recipe::ANY_AUX_VALUE))
            slot = getNonEmptySlot(item.id);
        else
            slot = getNonEmptySlot(item.id, item.getAuxValue());

        if (slot < 0) return count;

        // Try to remove all items, but if it's not enough,
        // we continue on another slot next time
        ItemInstance* slotItem = itemAt(slot);
        int toRemove = Mth::Min(count, slotItem->count);
        slotItem->count -= toRemove;
        count -= toRemove;

        if (slotItem->count <= 0) clearSlot(slot);
        //removeItem(slot, item.count);
    }
    return 0;
}

bool FillingContainer::hasResource(int type) const {
    if (_isCreative) return true;

    int slot = getSlot(type);
    if (slot < 0) return false;

    return true;
}

void FillingContainer::swapSlots(int from, int to) {
    ItemInstance* tmp = itemAt(to);
    itemAt(to) = itemAt(from);
    itemAt(from) = tmp;
}

bool FillingContainer::add(ItemInstance* item) {
    if (_isCreative) return true;

    if (!item || item->isNull()) return true;

    if (!item->isDamaged()) {
        int lastSize;
        do {
            lastSize = item->count;
            item->count = addResource(*item);
        } while (item->count > 0 && item->count < lastSize);
        //if (item->count == lastSize && player->abilities.instabuild) {
        //  // silently destroy the item when having a full inventory
        //  item->count = 0;
        //  return true;
        //}
        return item->count < lastSize;
    }

    int slot = getFreeSlot();
    if (slot >= 0) {
        itemAt(slot) = ItemInstance::clone(item);
        //            items[slot] = item;
        //items[slot]->popTime = FillingContainer::POP_TIME_DURATION;
        linkEmptySlot(slot);
        item->count = 0;
        return true;
        //} else if (player->abilities.instabuild) {
        //  // silently destroy the item when having a full inventory
        //  item->count = 0;
        //  return true;
    }

    return false;
}

ItemInstance FillingContainer::removeItem(int slot, int count) {
    ItemInstance* item = getItem(slot);
    if (item) {
        if (count > item->count) count = item->count;
        item->count -= count;

        if (item->count <= 0) clearSlot(slot);
    }
    return ItemInstance();
}

void FillingContainer::setItem(int slot, ItemInstance* item) {
    if (slot < 0 || slot >= getContainerSize()) return;

    ItemInstance*& cell = itemAt(slot);
    const ItemInstance value = item ? *item : ItemInstance();
    if (cell)
        *cell = value;
    else
        cell = new ItemInstance(value);
}

ListTag FillingContainer::save() {
    if (_isCreative) return survivalItems;

    ListTag list;
    for (int i = 0; i < (int)items.size(); i++) {
        ItemInstance link;
        ItemInstance* item = items[i];
        if (i < numLinkedSlots) {
            link = ItemInstance(MAGIX_VAL, MAGIX_VAL, linkedSlots[i].inventorySlot);
            item = &link;
        }
        if (item == nullptr) continue;

        item->count = Mth::clamp(item->count, 0, 255);
        CompoundTag tag = item->save();
        tag.putByte("Slot", (char)i);
        list.add(std::move(tag));
    }
    return list;
}

void FillingContainer::load(const ListTag& inventoryList) {
    //LOGI("Load.inv-creative? {}. Size {}\n", _isCreative, items.size());
    if (_isCreative) {
        survivalItems = inventoryList;
        return;
    }

    clearInventory();

    //items = /*new*/ ItemInstance[INVENTORY_SIZE];
    for (int i = inventoryList.size() - 1; i >= 0; --i) {
        const CompoundTag* tag = inventoryList.getCompound(i);
        if (!tag) continue;
        const int slot = tag->getByte("Slot") & 0xff;

        ItemInstance* item = ItemInstance::fromTag(*tag);
        if (item != nullptr) {
            //LOGI("Loading {} as : {}@{}:{}\n", slot, item->id, item->getAuxValue(), item->count);
            // Special case! (don't we love them!). item->count == 255 means
            // we POINT to our real inventory item (from a selection slot).
            // This is ONLY AND ALWAYS used in Selection Slots at this moment.
            if (slot < numLinkedSlots) {
                if (slot < (int)items.size() && item->id == MAGIX_VAL && item->count == MAGIX_VAL) {
                    int invSlot = item->getAuxValue();
                    if (invSlot >= numLinkedSlots && invSlot < (int)items.size()) linkSlot(slot, invSlot, false);
                } else { // Something's wrong, shouldnt go here
                    LOGE(
                        "Error: Slot {} is selection slot (inventory size: {}) but id/count is {}/{}\n", slot,
                        (int)items.size(), item->id, item->count
                    );
                }
                delete item;
                continue;
            }

            //item->count = 3;
            if (slot < MAX_SLOTS && slot >= numLinkedSlots) {
                // Zero count (valid before, but not anymore), destroy
                if (item->count == 0) {
                    delete item;
                    continue;
                }
                // Suggesting the container is larger than it is, drop the item!
                if (slot >= (int)items.size()) {
                    doDrop(item, true);
                    continue;
                }

                fixBackwardCompabilityItem(*item);
                items[slot] = item;
            }
            //else if (slot >= 100 && slot < armor.length + 100) armor[slot - 100] = item;
            else {
                if (slot >= MAX_SLOTS) {
                    LOGE("Error: Too large slot ID in Inventory: {}!\n", slot);
                }
                delete item;
            }
        }
    }
    compressLinkedSlotList(0);
}

int FillingContainer::getContainerSize() const {
    int sz = static_cast<int>(items.size());
    if (sz != numTotalSlots) {
        LOGE("Error@getContainerSize: num items != InventorySize: {} != {}\n", sz, numTotalSlots);
    }
    return numTotalSlots;
}

ItemInstance* FillingContainer::getItem(int slot) {
    if (slot < 0 || slot >= getContainerSize()) return nullptr;

    // Real inventory slot
    if (slot >= numLinkedSlots) return itemAt(slot);

    return getLinked(slot); //@note
}

std::string FillingContainer::getName() const {
    return "Inventory";
}

int FillingContainer::getMaxStackSize() const {
    return MAX_INVENTORY_STACK_SIZE;
}

void FillingContainer::dropSlot(int slot, bool onlyClearContainer, bool randomly /*=false*/) {
    if (slot >= 0 && slot < numLinkedSlots) slot = linkedSlots[slot].inventorySlot;
    if (slot < 0 || slot >= getContainerSize()) return;

    if (itemAt(slot) && itemAt(slot)->count) {
        if (!onlyClearContainer) doDrop(itemAt(slot)->copy(), randomly);
        itemAt(slot)->count = 0;
        release(slot); //@itodo:
        compressLinkedSlotList(slot);
    }
}

void FillingContainer::dropAll(bool onlyClearContainer) {
    for (unsigned int i = numLinkedSlots; i < items.size(); i++) {
        dropSlot(i, onlyClearContainer, true);
    }
}

void FillingContainer::setContainerChanged() {}

bool FillingContainer::stillValid(Player* player) {
    return !player->removed;
}

bool FillingContainer::contains(ItemInstance* itemInstance) const {
    for (int i = 0; i < getContainerSize(); i++) {
        if (itemAt(i) != nullptr && itemAt(i)->matches(itemInstance)) return true;
    }
    return false;
}

int FillingContainer::getSlot(int tileId) const {
    for (int i = numLinkedSlots; i < getContainerSize(); i++) {
        if (itemAt(i) != nullptr && itemAt(i)->id == tileId) return i;
    }
    return -1;
}

int FillingContainer::getSlot(int tileId, int data) const {
    for (int i = numLinkedSlots; i < getContainerSize(); i++) {
        if (itemAt(i) != nullptr && itemAt(i)->id == tileId && itemAt(i)->getAuxValue() == data) return i;
    }
    return -1;
}

int FillingContainer::getNonEmptySlot(int tileId) const {
    for (int i = numLinkedSlots; i < getContainerSize(); i++) {
        if (itemAt(i) != nullptr && itemAt(i)->id == tileId && itemAt(i)->count > 0) return i;
    }
    return -1;
}

int FillingContainer::getNonEmptySlot(int tileId, int data) const {
    for (int i = numLinkedSlots; i < getContainerSize(); i++) {
        if (itemAt(i) != nullptr && itemAt(i)->id == tileId && itemAt(i)->getAuxValue() == data && itemAt(i)->count > 0)
            return i;
    }
    return -1;
}

int FillingContainer::getNumEmptySlots() {
    int numEmpty = 0;
    for (int i = numLinkedSlots; i < getContainerSize(); ++i) {
        if (!itemAt(i) || itemAt(i)->isNull()) ++numEmpty;
    }
    return numEmpty;
}

int FillingContainer::getNumLinkedSlots() {
    return numLinkedSlots;
}

int FillingContainer::getSlotWithRemainingSpace(const ItemInstance& item) {
    for (int i = 0; i < getContainerSize(); i++) {
        if (itemAt(i) != nullptr && itemAt(i)->id == item.id && itemAt(i)->isStackable() &&
            itemAt(i)->count < itemAt(i)->getMaxStackSize() && itemAt(i)->count < getMaxStackSize() &&
            (!itemAt(i)->isStackedByData() || itemAt(i)->getAuxValue() == item.getAuxValue())) {
            return i;
        }
    }
    return -1;
}

int FillingContainer::addResource(const ItemInstance& itemInstance) {
    int type = itemInstance.id;
    int count = itemInstance.count;

    if (itemInstance.getMaxStackSize() == 1) {
        int slot = getFreeSlot();
        if (slot < 0) return count;
        if (itemAt(slot) == nullptr) {
            itemAt(slot) = ItemInstance::clone(&itemInstance);
            linkEmptySlot(slot);
        } else if (itemAt(slot)->isNull()) {
            *itemAt(slot) = itemInstance;
            linkEmptySlot(slot);
        }
        return 0;
    }

    int slot = getSlotWithRemainingSpace(itemInstance);
    if (slot < 0) slot = getFreeSlot();
    if (slot < 0) return count;
    if (itemAt(slot) == nullptr) {
        itemAt(slot) = new ItemInstance(type, 0, itemInstance.getAuxValue());
    } else if (itemAt(slot)->isNull()) { //@attn: added when doing chests
        *itemAt(slot) = ItemInstance(type, 0, itemInstance.getAuxValue());
    }

    // Add the newly added item to a selections lot, if one's free
    linkEmptySlot(slot);

    int toAdd = count;

    if (toAdd > itemAt(slot)->getMaxStackSize() - itemAt(slot)->count) {
        toAdd = itemAt(slot)->getMaxStackSize() - itemAt(slot)->count;
    }

    if (toAdd > getMaxStackSize() - itemAt(slot)->count) {
        toAdd = getMaxStackSize() - itemAt(slot)->count;
    }

    if (toAdd == 0) return count;

    count -= toAdd;
    itemAt(slot)->count += toAdd;
    //items[slot]->popTime = POP_TIME_DURATION;

    return count;
}

int FillingContainer::getFreeSlot() const {
    for (int i = numLinkedSlots; i < getContainerSize(); i++) {
        if (itemAt(i) == nullptr || itemAt(i)->isNull()) return i;
    }
    return -1;
}

void FillingContainer::release(int slot) {
    if (itemAt(slot)) {
        delete itemAt(slot); // @itodo
        itemAt(slot) = nullptr;
    }
}

void FillingContainer::clearSlot(int slot) {
    if (slot < 0) return;

    if (slot < numLinkedSlots) {
        release(linkedSlots[slot].inventorySlot);
        linkedSlots[slot].inventorySlot = -1;
    } else {
        release(slot);
    }
    compressLinkedSlotList(slot);
}

int FillingContainer::addItem(ItemInstance* item) {
    for (unsigned int i = numLinkedSlots; i < items.size(); ++i)
        if (!items[i]) {
            items[i] = item;
            return i;
        }

    int newSize = static_cast<int>(items.size()) + 1;
    if (_isCreative && newSize > numTotalSlots) numTotalSlots = newSize;
    if (newSize <= numTotalSlots) {
        items.push_back(item);
        return newSize - 1;
    }
    LOGE("Error@addItem: adding an item to an already full inventory: {}!\n", item->getDescriptionId());
    delete item;
    return 0;
}

void FillingContainer::fixBackwardCompabilityItem(ItemInstance& item) {
    if (item.id == Tile::stoneSlabHalf->id) item.setAuxValue(item.getAuxValue() & StoneSlabTile::TYPE_MASK);
}

void FillingContainer::replace(std::vector<ItemInstance> newItems, int maxCount /* = -1 */) {
    clearInventory();
    const int newCount = static_cast<int>(newItems.size());
    maxCount = maxCount < 0 ? newCount : Mth::Min(newCount, maxCount);

    int base = numLinkedSlots;
    const int iMax = Mth::Min(getContainerSize() - base, maxCount);
    for (int i = 0; i < iMax; ++i) {
        replaceSlot(base + i, newItems[i].isNull() ? nullptr : &newItems[i]);
        //LOGI("Adding to slot: {} - {}\n", base + i, newItems[i].toString());
    }
}

void FillingContainer::replaceSlot(int slotId, ItemInstance* ins) {
    if (ins) {
        if (!itemAt(slotId)) itemAt(slotId) = new ItemInstance();
        *itemAt(slotId) = *ins;
    } else {
        release(slotId);
    }
}

// Special for this "selection based" inventory
bool FillingContainer::linkSlot(int selectionSlot, int inventorySlot, bool propagate) {
    if (selectionSlot < 0 || selectionSlot >= numLinkedSlots) return false;
    if (inventorySlot < numLinkedSlots || inventorySlot >= numTotalSlots) return false;
    if (inventorySlot == linkedSlots[selectionSlot].inventorySlot) return false;

    if (propagate) {
        int i = 0;
        for (; i < numLinkedSlots - 1; ++i)
            if (linkedSlots[i].inventorySlot == inventorySlot) break;
        for (; i > selectionSlot; --i) {
            linkedSlots[i].inventorySlot = linkedSlots[i - 1].inventorySlot;
        }
    }
    linkedSlots[selectionSlot].inventorySlot = inventorySlot;

    return true;
}

bool FillingContainer::linkEmptySlot(int inventorySlot) {
    // Check if we already got the inventory slot
    for (int i = 0; i < numLinkedSlots; ++i)
        if (linkedSlots[i].inventorySlot == inventorySlot) return true;

    // Check if there's an empty slot to place the new resource in
    for (int i = 0; i < numLinkedSlots; ++i) {
        ItemInstance* item = getLinked(i);
        if (!item) {
            linkedSlots[i].inventorySlot = inventorySlot;
            return true;
        }
    }
    return false;
}

void FillingContainer::unlinkSlot(int selectionSlot) {
    if (selectionSlot >= 0 && selectionSlot < numLinkedSlots) linkedSlots[selectionSlot] = LinkedSlot();
}

void FillingContainer::compressLinkedSlotList(int slot) {
    int i = slot - 1, j = 0;
    while (++i < numLinkedSlots) {
        linkedSlots[i - j] = linkedSlots[i];

        ItemInstance* item = getLinked(i);
        if (!item) ++j;
    }
    for (int k = i - j; k < i; ++k)
        linkedSlots[k].inventorySlot = -1;
}

void FillingContainer::doDrop(ItemInstance* item, bool randomly) {
    delete item;
}

ItemInstance* FillingContainer::getLinked(int slot) {
    // sanity checking to prevent exploits
    if (slot < numLinkedSlots && slot >= 0) {
        int i = linkedSlots[slot].inventorySlot;
        return (i >= numLinkedSlots && i < numTotalSlots) ? itemAt(i) : nullptr;
    }
    return nullptr;
}
