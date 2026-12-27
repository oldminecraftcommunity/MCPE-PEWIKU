#include "Inventory.h"
#include "Player.h"
#include "../../item/CreativeItems.h"
#include "../../item/DyePowderItem.h"
#include "../../level/material/Material.h"
#include "../../level/tile/Tile.h"

Inventory::Inventory(Player* player, bool creativeMode)
    : super(SurvivalSize + MAX_SELECTION_SIZE, MAX_SELECTION_SIZE, ContainerType::INVENTORY, creativeMode),
      player(player) {
    setupDefault();
    compressLinkedSlotList(0);
}

Inventory::~Inventory() = default;

ItemInstance* Inventory::getSelected() {
    return getLinked(selected);
}

void Inventory::selectSlot(int slot) {
    if (slot < MAX_SELECTION_SIZE && slot >= 0) selected = slot;
}

bool Inventory::moveToSelectedSlot(int inventorySlot, bool propagate) {
    return linkSlot(selected, inventorySlot, propagate);
}

int Inventory::getSelectionSize() {
    return MAX_SELECTION_SIZE;
}

void Inventory::setupDefault() {
    clearInventory();
    for (int i = 0; i < MAX_SELECTION_SIZE; ++i)
        linkedSlots[i] = LinkedSlot();

    if (_isCreative) addCreativeItems();
#if defined(DEBUG)
    else
        addTestItems();
#endif
}

void Inventory::addCreativeItems() {
    for (CreativeTab tab : {CreativeTab::Blocks, CreativeTab::Decorations, CreativeTab::Tools, CreativeTab::Items}) {
        for (const ItemInstance& item : getCreativeItems(tab)) {
            ItemInstance* added = new ItemInstance(item);
            added->count = 5;
            addItem(added);
        }
    }

    const ListedItem hotbar[MAX_SELECTION_SIZE] = {
        Item::sword_iron, Tile::stoneBrick,   Tile::redBrick,  Tile::rock,    Tile::dirt,
        Tile::wood,       Tile::stairs_brick, Tile::treeTrunk, Tile::sapling,
    };
    for (int i = 0; i < MAX_SELECTION_SIZE; ++i)
        linkedSlots[i] = LinkedSlot(getSlot(hotbar[i].id, hotbar[i].getAuxValue()));
}

#if defined(DEBUG)
void Inventory::addTestItems() {
    addItem(new ItemInstance(Item::ironIngot, 64));
    addItem(new ItemInstance(Item::ironIngot, 34));
    addItem(new ItemInstance(Tile::stonecutterBench));
    addItem(new ItemInstance(Tile::workBench));
    addItem(new ItemInstance(Tile::furnace));
    addItem(new ItemInstance(Tile::wood, 54));
    addItem(new ItemInstance(Item::stick, 14));
    addItem(new ItemInstance(Item::coal, 31));
    addItem(new ItemInstance(Tile::sand, 6));
    addItem(new ItemInstance(Item::dye_powder, 23, DyePowderItem::PURPLE));
}
#endif

void Inventory::clearInventoryWithDefault() {
    clearInventory();
    setupDefault();
}

void Inventory::setCreative(bool isCreative) {
    if (isCreative == _isCreative) return;

    const ListTag survivalItems = save();
    _isCreative = isCreative;
    numTotalSlots = SurvivalSize + MAX_SELECTION_SIZE;
    load(survivalItems);
    if (isCreative) setupDefault();
}

void Inventory::clearItems() {
    load(ListTag());
}

int Inventory::getAttackDamage(Entity* entity) {
    ItemInstance* item = getSelected();
    if (item != nullptr) return item->getAttackDamage(entity);
    return 1;
}

bool Inventory::canDestroy(Tile* tile) {
    if (tile->material->isAlwaysDestroyable()) return true;

    ItemInstance* item = getSelected();
    if (item != nullptr) return item->canDestroySpecial(tile);
    return false;
}

float Inventory::getDestroySpeed(Tile* tile) {
    ItemInstance* item = getSelected();
    if (item && item->id >= 256) {
        return Item::items[item->id]->getDestroySpeed(nullptr, tile);
    }
    return 1.0f;
}

bool Inventory::moveToSelectionSlot(int selectionSlot, int inventorySlot, bool propagate) {
    return linkSlot(selectionSlot, inventorySlot, propagate);
}

bool Inventory::moveToEmptySelectionSlot(int inventorySlot) {
    return linkEmptySlot(inventorySlot);
}

void Inventory::moveToHotbar(int hotbarSlot, int inventorySlot) {
    for (int i = 0; i < numLinkedSlots; ++i)
        if (linkedSlots[i].inventorySlot == inventorySlot) linkedSlots[i] = linkedSlots[hotbarSlot];
    linkedSlots[hotbarSlot].inventorySlot = inventorySlot;
}

std::vector<int> Inventory::getHotbar() const {
    std::vector<int> inventorySlots;
    for (int i = 0; i < numLinkedSlots; ++i) {
        int slot = linkedSlots[i].inventorySlot;
        if (slot < numLinkedSlots) slot = NO_SLOT;
        inventorySlots.push_back(slot);
    }
    return inventorySlots;
}

void Inventory::setHotbar(const std::vector<int>& inventorySlots) {
    for (int i = 0; i < numLinkedSlots; ++i) {
        const int slot = i < (int)inventorySlots.size() ? inventorySlots[i] : NO_SLOT;
        linkedSlots[i].inventorySlot = slot >= numLinkedSlots && slot < numTotalSlots ? slot : NO_SLOT;
    }
}

void Inventory::selectInventorySlot(int inventorySlot) {
    const bool isEmpty = inventorySlot < numLinkedSlots || !getItem(inventorySlot);
    for (int i = 0; i < numLinkedSlots; ++i) {
        if (isEmpty ? !getLinked(i) : linkedSlots[i].inventorySlot == inventorySlot) {
            selected = i;
            return;
        }
    }
    if (!isEmpty) moveToSelectedSlot(inventorySlot, false);
}

void Inventory::doDrop(ItemInstance* item, bool randomly) {
    player->drop(item, randomly);
}

bool Inventory::stillValid(Player* player) {
    if (this->player->removed) return false;
    if (player->distanceToSqr(this->player) > 8 * 8) return false;
    return true;
}

bool Inventory::add(ItemInstance* item) {
    if (_isCreative || player->hasFakeInventory) return true;

    return super::add(item);
}

bool Inventory::removeItem(const ItemInstance* samePtr) {
    for (int i = MAX_SELECTION_SIZE; i < (int)items.size(); ++i) {
        if (items[i] == samePtr) {
            clearSlot(i);
            return true;
        }
    }
    return false;
}
