#include "FurnaceScreen.h"
#include "../../style/ControlState.h"
#include "../../style/Frames.h"
#include "../../style/Icons.h"
#include "../../style/SmallText.h"
#include "../../../Minecraft.h"
#include "../../../player/LocalPlayer.h"
#include "../../../renderer/Textures.h"
#include "../../../renderer/entity/ItemRenderer.h"
#include "../../../../locale/I18n.h"
#include "../../../../network/RakNetInstance.h"
#include "../../../../network/packet/ContainerSetSlotPacket.h"
#include "../../../../platform/input/Mouse.h"
#include "../../../../util/Mth.h"
#include "../../../../world/entity/player/Inventory.h"
#include "../../../../world/inventory/FurnaceMenu.h"
#include "../../../../world/item/crafting/FurnaceRecipes.h"
#include "../../../../world/level/Level.h"
#include "../../../../world/level/tile/entity/FurnaceTileEntity.h"

constexpr int Ingredient = FurnaceTileEntity::SLOT_INGREDIENT;
constexpr int Fuel = FurnaceTileEntity::SLOT_FUEL;
constexpr int Result = FurnaceTileEntity::SLOT_RESULT;
constexpr int TextColor = 0xfff0f0f0;

FurnaceScreen::FurnaceScreen(Player* player, FurnaceTileEntity* furnace)
    : super(new FurnaceMenu(furnace)),
      player(player),
      furnace(furnace),
      ownFurnace(furnace->clientSideOnly ? furnace : nullptr),
      header("furnaceScreen.header"),
      chosenSlot(Ingredient),
      pane(this) {
    for (int slot = 0; slot < SlotCount; ++slot) {
        slotButtons[slot].onClick = [this, slot] { clickSlot(slot); };
        buttons.push_back(&slotButtons[slot]);
    }
    header.right = {&closeButton};
    addHeader(header);
}

FurnaceScreen::~FurnaceScreen() = default;

void FurnaceScreen::init() {
    super::init();
    findItems();
}

void FurnaceScreen::setupPositions() {
    header.width = width;
    header.layout(*font);
    const int labelWidth =
        Mth::Max(font->width(I18n::get("furnaceScreen.input")), font->width(I18n::get("furnaceScreen.fuel")));
    layout = FurnaceScreenLayout::calculate(width, height, HeaderBar::Height, labelWidth);
    slotButtons[Ingredient].setArea(layout.ingredient);
    slotButtons[Fuel].setArea(layout.fuel);
    slotButtons[Result].setArea(layout.result);
    pane.setFrame(layout.items);
}

void FurnaceScreen::findItems() {
    std::vector<int> found;
    Inventory* inventory = player->inventory;
    for (int slot = inventory->getNumLinkedSlots(); slot < inventory->getContainerSize(); ++slot) {
        const ItemInstance* item = inventory->getItem(slot);
        if (item && (FurnaceTileEntity::isFuel(*item) || FurnaceRecipes::getInstance()->isFurnaceItem(item->id)))
            found.push_back(slot);
    }
    if (found == inventorySlots) return;
    inventorySlots = found;
    pane.setCount((int)found.size());
}

void FurnaceScreen::tick() {
    findItems();
    super::tick();
}

std::vector<InventoryPane*> FurnaceScreen::getPanes() {
    return {&pane};
}

const ItemInstance* FurnaceScreen::getItem(const InventoryPane* pane, int index) {
    return player->inventory->getItem(inventorySlots[index]);
}

bool FurnaceScreen::isAllowed(int index) {
    const ItemInstance* item = player->inventory->getItem(inventorySlots[index]);
    if (!item) return false;
    return chosenSlot == Fuel ? FurnaceTileEntity::isFuel(*item)
                              : FurnaceRecipes::getInstance()->isFurnaceItem(item->id);
}

bool FurnaceScreen::moveItem(const InventoryPane* pane, int index, int count) {
    const int inventorySlot = inventorySlots[index];
    const ItemInstance* item = player->inventory->getItem(inventorySlot);
    const ItemInstance* target = furnace->getItem(chosenSlot);
    if (!item) return false;

    const bool isEmpty = furnace->isSlotEmpty(chosenSlot);
    if (!isEmpty && !ItemInstance::isStackable(item, target)) return false;
    const int present = isEmpty ? 0 : target->count;
    const int moved = Mth::Min(Mth::Min(count, item->count), item->getMaxStackSize() - present);
    if (moved <= 0) return false;

    ItemInstance stack(*item);
    stack.count = present + moved;
    furnace->setItem(chosenSlot, &stack);
    player->inventory->removeItem(inventorySlot, moved);
    sendSlot(chosenSlot);
    return true;
}

void FurnaceScreen::takeOut(int slot) {
    if (furnace->isSlotEmpty(slot)) return;
    ItemInstance taken = *furnace->getItem(slot);
    ItemInstance nothing;
    furnace->setItem(slot, &nothing);
    sendSlot(slot);

    player->inventory->add(&taken);
    if (taken.count > 0) player->drop(new ItemInstance(taken), false);
}

void FurnaceScreen::sendSlot(int slot) {
    if (!minecraft->level->isClientSide) return;
    ContainerSetSlotPacket packet(menu->containerId, slot, *furnace->getItem(slot));
    minecraft->raknetInstance->send(packet);
}

void FurnaceScreen::clickSlot(int slot) {
    // The first click chooses a slot, the next one empties it. The result cannot be chosen.
    if (slot == Result || slot == chosenSlot)
        takeOut(slot);
    else
        chosenSlot = slot;
}

void FurnaceScreen::mouseClicked(const MouseAction& event) {
    const int x = Gui::scale.pixelAt(event.x), y = Gui::scale.pixelAt(event.y);
    super::mouseClicked(event);
    if (event.action != MouseAction::ACTION_RIGHT) return;
    for (int slot = 0; slot < SlotCount; ++slot)
        if (slotButtons[slot].pointInside(x, y)) takeOut(slot);
}

ItemInstance FurnaceScreen::getResult() const {
    if (!furnace->isSlotEmpty(Result)) return *furnace->getItem(Result);
    if (furnace->isSlotEmpty(Ingredient)) return ItemInstance();
    return FurnaceRecipes::getInstance()->getResult(furnace->getItem(Ingredient)->id);
}

const ItemInstance* FurnaceScreen::getHoveredItem() {
    for (int slot = 0; slot < SlotCount; ++slot)
        if (slotButtons[slot].selected) return furnace->getItem(slot);
    return super::getHoveredItem();
}

void FurnaceScreen::renderContent() {
    for (int slot = 0; slot < SlotCount; ++slot)
        renderSlot(slot);
    renderProgress();
    renderLabel("furnaceScreen.input", layout.ingredient, layout.inputLabelY);
    renderLabel("furnaceScreen.fuel", layout.fuel, layout.fuelLabelY);
    renderLabel("furnaceScreen.result", layout.result, layout.resultLabelY);

    const ItemInstance item = getResult();
    if (item.isNull()) return;
    if (furnace->isSlotEmpty(Result))
        ItemRenderer::renderGuiItem(
            minecraft->textures, &item, layout.result.x + 8.0f, layout.result.y + 8.0f, 16, 0.5f
        );

    const IntRectangle& area = layout.description;
    int y = area.y;
    for (const std::string& line :
         font->wrapWords(I18n::getDescriptionString(item), (float)area.w, area.h / font->lineHeight)) {
        drawCenteredString(font, line, area.x + area.w / 2, y, TextColor);
        y += font->lineHeight;
    }
}

void FurnaceScreen::renderLabel(const char* textId, const IntRectangle& slot, int y) {
    drawCenteredString(font, I18n::get(textId), slot.x + slot.w / 2, y, TextColor);
}

void FurnaceScreen::renderSlot(int slot) {
    const Button& button = slotButtons[slot];
    const float x = (float)button.x, y = (float)button.y;
    drawInState(getControlState(true, button.held, button.selected), [&] {
        Frames::draw(minecraft, Frames::Sunken, button.getArea());
    });
    glEnable2(GL_BLEND);
    if (slot == chosenSlot) Frames::draw(minecraft, Frames::Chosen, button.getArea().inset(-2));

    if (furnace->isSlotEmpty(slot)) return;
    const ItemInstance* item = furnace->getItem(slot);
    ItemRenderer::renderGuiItem(minecraft->textures, item, x + 8, y + 8);
    SmallText::drawCount(*minecraft->font, item->count, x + 7, y + 7);
}

void FurnaceScreen::renderProgress() {
    const IntRectangle& flames = Icons::Flames.rect;
    const IntRectangle& arrow = Icons::Arrow.rect;
    const float flamesX = layout.ingredient.x + (layout.ingredient.w - flames.w) / 2.0f;
    const float flamesY = (layout.ingredient.bottom() + layout.fuel.y - flames.h) / 2.0f;
    const float arrowX = (layout.ingredient.right() + layout.result.x - arrow.w) / 2.0f;
    const float arrowY = layout.result.y + (layout.result.h - arrow.h) / 2.0f;

    const int left = furnace->getLitProgress(flames.h), done = furnace->getBurnProgress(arrow.w);
    Icons::draw(minecraft, Icons::EmptyFlames, flamesX, flamesY);
    Icons::drawPart(minecraft, Icons::Flames, flamesX, flamesY, IntRectangle(0, flames.h - left, flames.w, left));
    Icons::draw(minecraft, Icons::EmptyArrow, arrowX, arrowY);
    Icons::drawPart(minecraft, Icons::Arrow, arrowX, arrowY, IntRectangle(0, 0, done, arrow.h));
}
