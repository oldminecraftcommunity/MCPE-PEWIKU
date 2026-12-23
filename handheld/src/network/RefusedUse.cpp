#include "RefusedUse.h"
#include "RakNetInstance.h"
#include "packet/ContainerSetSlotPacket.h"
#include "packet/UpdateBlockPacket.h"
#include "packet/UseItemPacket.h"
#include "../world/Facing.h"
#include "../world/entity/player/Inventory.h"
#include "../world/entity/player/Player.h"
#include "../world/level/Level.h"

void RefusedUse::takeBack(IRakNetInstance& network, const Player& guest, const UseItemPacket& use) {
    const auto sendBlock = [&](int x, int y, int z) {
        UpdateBlockPacket packet(x, y, z, guest.level->getTile(x, y, z), guest.level->getData(x, y, z));
        network.send(guest.owner, packet);
    };
    sendBlock(use.x, use.y, use.z);
    sendBlock(use.x + Facing::STEP_X[use.face], use.y + Facing::STEP_Y[use.face], use.z + Facing::STEP_Z[use.face]);

    // Tools are not spent, and the guest may have worn this one since
    const ItemInstance* item = guest.inventory->getSelected();
    if (guest.abilities.instabuild || !item || !item->isStackable()) return;
    const int slot = guest.inventory->getHotbar()[guest.inventory->selected] - Inventory::MAX_SELECTION_SIZE;
    ContainerSetSlotPacket packet(InventoryMenu::CONTAINER_ID, slot, *item);
    network.send(guest.owner, packet);
}
