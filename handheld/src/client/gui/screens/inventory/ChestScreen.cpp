#include "ChestScreen.h"
#include "ContainerLayouts.h"
#include "../../../Minecraft.h"
#include "../../../player/LocalPlayer.h"
#include "../../../renderer/entity/ItemRenderer.h"
#include "../../../../locale/I18n.h"
#include "../../../../network/RakNetInstance.h"
#include "../../../../network/packet/ContainerSetSlotPacket.h"
#include "../../../../util/Mth.h"
#include "../../../../world/entity/player/Inventory.h"
#include "../../../../world/inventory/ChestMenu.h"
#include "../../../../world/level/Level.h"
#include "../../../../world/level/tile/entity/ChestTileEntity.h"
#include <algorithm>

constexpr float FlightSeconds = 0.3f;

ChestScreen::ChestScreen(Player* player, ChestTileEntity* chest)
    : super(new ChestMenu(chest)),
      player(player),
      chest(chest),
      playerHeader("chestScreen.header.player"),
      chestHeader(chest->getPair() ? "chestScreen.header.large" : "chestScreen.header.small"),
      playerPane(this),
      chestPane(this) {
    playerPane.setCount(player->inventory->getContainerSize() - player->inventory->getNumLinkedSlots());
    chestPane.setCount(chest->getContainerSize());
    chestHeader.right = {&closeButton};
    addHeader(playerHeader);
    addHeader(chestHeader);
}

void ChestScreen::setupPositions() {
    const int half = width / 2;
    playerHeader.width = chestHeader.x = half;
    chestHeader.width = width - half;
    playerHeader.layout(*font);
    chestHeader.layout(*font);

    playerPane.setFrame(ChestScreenLayout::placeFrame(0, half, height, HeaderBar::Height));
    chestPane.setFrame(ChestScreenLayout::placeFrame(half, width - half, height, HeaderBar::Height));
}

std::vector<InventoryPane*> ChestScreen::getPanes() {
    return {&playerPane, &chestPane};
}

const ItemInstance* ChestScreen::getItem(const InventoryPane* pane, int index) {
    FillingContainer* container = chest;
    if (pane == &playerPane) container = player->inventory;
    return container->getItem(index + container->getNumLinkedSlots());
}

bool ChestScreen::moveItem(const InventoryPane* pane, int index, int count) {
    const bool toChest = pane == &playerPane;
    FillingContainer* from = chest;
    FillingContainer* to = player->inventory;
    InventoryPane* fromPane = &chestPane;
    InventoryPane* toPane = &playerPane;
    if (toChest) {
        std::swap(from, to);
        std::swap(fromPane, toPane);
    }

    const int slot = index + from->getNumLinkedSlots();
    const ItemInstance* item = from->getItem(slot);
    if (!item || item->isNull()) return false;

    std::vector<ItemInstance> before;
    for (int i = 0; i < toPane->getCount(); ++i) {
        const ItemInstance* target = getItem(toPane, i);
        before.push_back(target ? *target : ItemInstance());
    }

    const int wanted = Mth::Min(count, item->count);
    ItemInstance moving(*item);
    moving.count = wanted;
    to->add(&moving);
    const int moved = wanted - moving.count;
    if (moved <= 0) return false;

    const ItemInstance icon(*item);
    from->removeItem(slot, moved);
    if (!toChest) sendChestSlot(slot);

    for (int i = 0; i < toPane->getCount(); ++i) {
        if (ItemInstance::matchesNulls(&before[i], getItem(toPane, i))) continue;
        addFlyingItem(icon, *fromPane, index, *toPane, i);
        if (toChest) sendChestSlot(i);
    }
    return true;
}

void ChestScreen::sendChestSlot(int slot) {
    if (!minecraft->level->isClientSide) return;
    const ItemInstance* item = chest->getItem(slot);
    ContainerSetSlotPacket packet(menu->containerId, slot, item ? *item : ItemInstance());
    minecraft->raknetInstance->send(packet);
}

void ChestScreen::addFlyingItem(
    const ItemInstance& item, InventoryPane& from, int fromIndex, InventoryPane& to, int toIndex
) {
    const auto source = from.getCell(fromIndex), target = to.getCell(toIndex);
    flyingItems.push_back({item, getTimeS(), source.x, source.y, target.x, target.y});
}

void ChestScreen::renderContent() {
    const double now = getTimeS();
    flyingItems.erase(
        std::remove_if(
            flyingItems.begin(), flyingItems.end(),
            [now](const FlyingItem& flying) { return now - flying.startTime > FlightSeconds; }
        ),
        flyingItems.end()
    );
    if (flyingItems.empty()) return;

    const IntRectangle& left = playerPane.getFrame();
    const IntRectangle& right = chestPane.getFrame();
    glEnable2(GL_SCISSOR_TEST);
    minecraft->gui.setScissorRect(IntRectangle(left.x, left.y, right.x + right.w - left.x, left.h));
    for (const FlyingItem& flying : flyingItems) {
        const float progress = (float)(now - flying.startTime) / FlightSeconds;
        const float x = Mth::lerp(flying.fromX, flying.toX, progress * progress);
        const float y = Mth::lerp(flying.fromY, flying.toY, progress * progress);
        ItemRenderer::renderGuiItem(minecraft->textures, &flying.item, x + 5, y + 5);
    }
    glDisable2(GL_SCISSOR_TEST);
}
