#include "InventoryMirror.h"

#include "../../network/RakNetInstance.h"
#include "../../network/packet/ContainerSetContentPacket.h"
#include "../../network/packet/ContainerSetSlotPacket.h"
#include "../../world/entity/player/Inventory.h"
#include "../../world/entity/player/Player.h"

InventoryMirror::InventoryMirror(Player& player, IRakNetInstance& raknetInstance)
    : player(player), raknetInstance(raknetInstance) {}

void InventoryMirror::start(BaseContainerMenu& menu) {
    menu.setListener(this);
    if (&menu == &player.inventoryMenu) sentHotbar = player.inventory->getHotbar();
}

void InventoryMirror::tick() {
    player.armorMenu.broadcastChanges();
    player.inventoryMenu.broadcastChanges();
    if (player.inventoryMenu.listener) sendHotbar();
}

void InventoryMirror::slotChanged(BaseContainerMenu* menu, int slot, const ItemInstance& item, bool isResultSlot) {
    ContainerSetSlotPacket packet(menu->containerId, slot, item);
    raknetInstance.send(packet);
}

void InventoryMirror::sendHotbar() {
    const std::vector<int> hotbar = player.inventory->getHotbar();
    if (hotbar == sentHotbar) return;
    sentHotbar = hotbar;

    ContainerSetContentPacket packet(InventoryMenu::CONTAINER_ID, {});
    packet.hotbar = hotbar;
    raknetInstance.send(packet);
}
