#include "InventoryMenu.h"
#include "../Container.h"
#include "../entity/player/Inventory.h"
#include "../entity/player/Player.h"

InventoryMenu::InventoryMenu(Player& player) : super(ContainerType::INVENTORY), player(player) {
    containerId = CONTAINER_ID;
}

InventoryMenu::ItemList InventoryMenu::getItems() {
    ItemList out;
    for (int i = Inventory::MAX_SELECTION_SIZE; i < player.inventory->getContainerSize(); ++i) {
        const ItemInstance* item = player.inventory->getItem(i);
        out.push_back(item ? *item : ItemInstance());
    }
    return out;
}

void InventoryMenu::setSlot(int slot, ItemInstance* item) {
    const int inventorySlot = Inventory::MAX_SELECTION_SIZE + slot;
    if (slot < 0 || inventorySlot >= player.inventory->getContainerSize()) return;
    player.inventory->replaceSlot(inventorySlot, item && item->count > 0 ? item : nullptr);
}
