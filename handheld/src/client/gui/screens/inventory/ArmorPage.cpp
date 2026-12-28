#include "ArmorPage.h"
#include "../../style/ControlState.h"
#include "../../style/Icons.h"
#include "../../../Minecraft.h"
#include "../../../renderer/Tesselator.h"
#include "../../../renderer/Textures.h"
#include "../../../player/LocalPlayer.h"
#include "../../../renderer/entity/ItemRenderer.h"
#include "../../../../locale/I18n.h"
#include "../../../../world/entity/player/Inventory.h"
#include "../../../../world/item/ArmorItem.h"

constexpr int BodySlots = ArmorPageLayout::Slots;

ArmorPage::ArmorPage(Minecraft* minecraft) : InventoryPage(minecraft), slots(findArmor()), pane(this) {
    pane.emptyText = I18n::get("inventoryScreen.noArmor");
    pane.setCount((int)slots.size());
    for (int i = 0; i < BodySlots; ++i) {
        bodyButtons[i].onClick = [this, i] { takeOff(i); };
        buttons.push_back(&bodyButtons[i]);
    }
}

void ArmorPage::setupPositions(const IntRectangle& area) {
    layout = ArmorPageLayout::calculate(area);
    for (int i = 0; i < BodySlots; ++i)
        bodyButtons[i].setArea(layout.slot(i));
    pane.setFrame(layout.list);
}

std::vector<int> ArmorPage::findArmor() const {
    std::vector<int> found;
    Inventory* inventory = minecraft->player->inventory;
    for (int slot = Inventory::MAX_SELECTION_SIZE; slot < inventory->getContainerSize(); ++slot)
        if (ItemInstance::isArmorItem(inventory->getItem(slot))) found.push_back(slot);
    return found;
}

void ArmorPage::tick() {
    const std::vector<int> found = findArmor();
    if (found != slots) {
        slots = found;
        pane.setCount((int)slots.size());
    }
    for (int i = 0; i < BodySlots; ++i)
        bodyButtons[i].active = ItemInstance::isArmorItem(minecraft->player->getArmor(i));
    pane.tick();
}

void ArmorPage::takeOff(int bodySlot) {
    Player* player = minecraft->player;
    ItemInstance* worn = player->getArmor(bodySlot);
    if (!worn) return;
    if (!player->inventory->add(worn)) player->drop(new ItemInstance(*worn), false);
    player->setArmor(bodySlot, nullptr);
}

bool ArmorPage::addItem(const InventoryPane* pane, int index) {
    Player* player = minecraft->player;
    const ItemInstance item = *player->inventory->getItem(slots[index]);
    const int bodySlot = ((ArmorItem*)item.getItem())->slot;

    // The free slot is for the armor that was worn
    player->inventory->clearSlot(slots[index]);
    takeOff(bodySlot);
    player->setArmor(bodySlot, &item);
    return true;
}

bool ArmorPage::isAllowed(int index) {
    return ItemInstance::isArmorItem(minecraft->player->inventory->getItem(slots[index]));
}

const ItemInstance* ArmorPage::getItem(const InventoryPane* pane, int index) {
    return minecraft->player->inventory->getItem(slots[index]);
}

HoveredItem ArmorPage::getHoveredItem() {
    for (int i = 0; i < BodySlots; ++i) {
        const Button& button = bodyButtons[i];
        if (button.selected && button.active) return HoveredItem(minecraft->player->getArmor(i));
    }
    const int index = pane.getHoveredIndex();
    if (index < 0) return HoveredItem();
    return HoveredItem(minecraft->player->inventory->getItem(slots[index]), slots[index]);
}

void ArmorPage::render(int xm, int ym, float a) {
    pane.render(minecraft, xm, ym);

    for (int i = 0; i < BodySlots; ++i)
        renderWornItem(i);

    Frames::draw(minecraft, Frames::List, layout.player);
    const float middle = (float)layout.player.x + (float)layout.player.w / 2;
    figure.render(minecraft, middle, (float)layout.modelFeetY, layout.modelScale, a);
}

void ArmorPage::renderWornItem(int bodySlot) {
    const Button& button = bodyButtons[bodySlot];
    const float x = button.x + (button.width - 16) / 2.0f, y = button.y + (button.height - 16) / 2.0f;
    drawInState(getControlState(true, button.held, button.selected && button.active), [&] {
        Frames::draw(minecraft, Frames::Slot, button.getArea());
    });
    glEnable2(GL_BLEND);

    const ItemInstance* item = minecraft->player->getArmor(bodySlot);
    if (item && !item->isNull()) {
        ItemRenderer::renderGuiItem(minecraft->textures, item, x, y);
        glDisable2(GL_TEXTURE_2D);
        ItemRenderer::renderGuiItemDecorations(item, x, y);
        glEnable2(GL_TEXTURE_2D);
    } else {
        Icons::draw(minecraft, Icons::EmptyArmor[bodySlot], button.getArea(), ControlState::Normal);
    }
}
