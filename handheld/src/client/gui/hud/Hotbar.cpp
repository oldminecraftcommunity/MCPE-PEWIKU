#include "Hotbar.h"
#include "../Gui.h"
#include "../IntRectangle.h"
#include "../Screen.h"
#include "../style/Colors.h"
#include "../style/Frames.h"
#include "../style/SmallText.h"
#include "../../IConfigListener.h"
#include "../../Minecraft.h"
#include "../../gamemode/GameMode.h"
#include "../../player/LocalPlayer.h"
#include "../../player/input/touchscreen/TouchControlsInput.h"
#include "../../renderer/Tesselator.h"
#include "../../renderer/Textures.h"
#include "../../renderer/entity/ItemRenderer.h"
#include "../../../platform/input/Mouse.h"
#include "../../../platform/time.h"
#include "../../../util/Mth.h"
#include "../../../world/entity/player/Inventory.h"
#include "../../../world/level/Level.h"

using HotbarLayout::SlotStep;
constexpr int SlotBorder = 3; // the border is between the edge of the bar and an icon
constexpr int IconSize = 16;
constexpr int DropTicks = 40, DropDelayTicks = 3; // a click shows no progress
constexpr int SplitControlsSlots = 6;             // at most
constexpr float FlashSeconds = 0.2f;
constexpr float NameSeconds = 1, NameFadeSeconds = 0.25f;

// Our picture of a bar with one slot: the left edge, the slot and the right edge
static const Sheet& SlotSheet = NewSheets::Hotbar;

Hotbar::Hotbar(Minecraft* minecraft)
    : minecraft(minecraft), slots(Inventory::MAX_SELECTION_SIZE), nameSeconds(NameSeconds) {}

void Hotbar::onConfigChanged(const Config& config) {
    cancelHold();
    if (!minecraft->useTouchscreen()) {
        slots = Inventory::MAX_SELECTION_SIZE;
        return;
    }

    slots = TouchControlsInput::makeLayout(*minecraft).countSlots(config.pixelCalc.millimetersToPixels(1));
    if (minecraft->options.isJoyTouchArea) slots = Mth::Min(slots, SplitControlsSlots);

    if (minecraft->player) {
        Inventory* inventory = minecraft->player->inventory;
        if (!isItemSlot(inventory->selected)) inventory->selectSlot(getItemSlots() - 1);
    }
    if (!isItemSlot(flashedSlot)) flashedSlot = -1;
}

IntRectangle Hotbar::getBounds() const {
    return HotbarLayout::place(minecraft->width, minecraft->height, Gui::scale, slots);
}

int Hotbar::getItemSlots() const {
    return minecraft->useTouchscreen() ? slots - 1 : slots;
}

int Hotbar::getSlotAt(int x, int y) const {
    return HotbarLayout::slotAt(getBounds(), Gui::scale, x, y);
}

IntRectangle Hotbar::getTouchArea(int edge) const {
    const IntRectangle area = getBounds().inset(-3 * Gui::scale.value);
    const int left = edge < 0 ? 0 : area.x, right = edge > 0 ? minecraft->width : area.right();
    return {left, area.y, right - left, minecraft->height - area.y};
}

void Hotbar::click(int x, int y) {
    const int slot = getSlotAt(x, y);
    if (slot < 0) return;
    if (isItemSlot(slot)) {
        Inventory* inventory = minecraft->player->inventory;
        inventory->selectSlot(slot);
        heldSlot = inventory->getItem(slot) ? slot : -1;
        heldTicks = 0;
        showItemName();
    } else if (minecraft->screen) {
        minecraft->setScreen(nullptr);
    } else {
        minecraft->screenChooser.setScreen(SCREEN_INVENTORY);
    }
}

void Hotbar::trackHold(const MouseAction& event) {
    if (heldSlot < 0) return;
    if (event.action == MouseAction::ACTION_LEFT ||
        (event.action == MouseAction::ACTION_MOVE && getSlotAt(event.x, event.y) != heldSlot))
        cancelHold();
}

void Hotbar::flash(int slot) {
    flashedSlot = slot;
    flashStart = getTimeS();
}

void Hotbar::drop(int slot) {
    Inventory* inventory = minecraft->player->inventory;
    if (minecraft->isCreativeMode())
        inventory->unlinkSlot(slot);
    else
        inventory->dropSlot(slot, false);
}

void Hotbar::tick() {
    if (nameSeconds < NameSeconds) nameSeconds += 1.0f / SharedConstants::TicksPerSecond;

    if (heldSlot < 0) return;
    const bool isShown = minecraft->screen ? minecraft->screen->hasHotbar() : !minecraft->options.hideGui;
    if (!isShown || !Mouse::isButtonDown(MouseAction::ACTION_LEFT) ||
        getSlotAt(Mouse::getX(), Mouse::getY()) != heldSlot || !minecraft->player->inventory->getItem(heldSlot)) {
        cancelHold();
        return;
    }
    if (++heldTicks < DropTicks) return;

    drop(heldSlot);
    minecraft->level->playSound(minecraft->player, "random.pop", 0.3f, 1);
    cancelHold();
}

bool Hotbar::isHeldToDrop() const {
    return heldSlot >= 0 && heldTicks >= DropDelayTicks;
}

void Hotbar::render(float a, float alpha) {
    glEnable2(GL_BLEND);
    glBlendFunc2(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    const IntRectangle bar = getBounds();
    glPushMatrix2();
    glTranslatef2(Gui::scale.toGui((float)bar.x), Gui::scale.toGui((float)bar.y), 0.f);
    renderSlots(alpha);
    if (isHeldToDrop()) renderDropProgress(a);
    if (flashedSlot >= 0) renderFlash();
    renderChosenFrame();
    renderItems();
    glPopMatrix2();
}

void Hotbar::renderSlots(float alpha) {
    const float texel = 1.0f / SlotSheet.width;
    const float bottom = Height, v1 = Height * texel;

    minecraft->textures->loadAndBindTexture(SlotSheet.name);
    glColor4f2(1.f, 1.f, 1.f, alpha);
    Tesselator& t = Tesselator::instance;
    t.begin();
    // From one column of the picture to another
    const auto draw = [&](int x, int width, int from, int to) {
        const float left = (float)x, right = (float)(x + width), u0 = from * texel, u1 = to * texel;
        t.vertexUV(left, bottom, 0, u0, v1);
        t.vertexUV(right, bottom, 0, u1, v1);
        t.vertexUV(right, 0, 0, u1, 0);
        t.vertexUV(left, 0, 0, u0, 0);
    };
    if (minecraft->options.hotbarLines) {
        draw(0, 1, 0, 1);
        for (int slot = 0; slot < slots; ++slot)
            draw(1 + SlotStep * slot, SlotStep, 1, 1 + SlotStep);
        draw(1 + SlotStep * slots, 1, 1 + SlotStep, 2 + SlotStep);
    } else {
        // One long slot
        constexpr int End = 5, Middle = 9;
        const int middleWidth = SlotStep * slots + 2 - 2 * End;
        draw(0, End, 0, End);
        draw(End, middleWidth, Middle, Middle + 1);
        draw(End + middleWidth, End, SlotStep + 2 - End, SlotStep + 2);
    }
    t.draw();
    glColor4f2(1.f, 1.f, 1.f, 1.f);

    if (!minecraft->useTouchscreen()) return;
    // Three dots for the inventory
    const float dotsX = SlotBorder + SlotStep * (slots - 1) + 2.f, dotsY = SlotBorder + 7;
    for (int dot = 0; dot < 3; ++dot)
        fill(dotsX + 5 * dot, dotsY, dotsX + 5 * dot + 2, dotsY + 2, Colors::White);
    glEnable2(GL_BLEND);
}

void Hotbar::renderDropProgress(float a) {
    const float share = Mth::Min(1.0f, (heldTicks + a) / DropTicks);
    const float x = (float)(SlotBorder + SlotStep * heldSlot), bottom = SlotBorder + IconSize;
    fill(x, bottom - IconSize * share, x + IconSize, bottom, ControlColors::Drop);
    glEnable2(GL_BLEND);
}

void Hotbar::renderFlash() {
    const float since = (float)(getTimeS() - flashStart);
    if (since > FlashSeconds) {
        flashedSlot = -1;
        return;
    }
    const int alpha = (int)(0x51 - 0x50 * Mth::cos(10 * Mth::TWO_PI * since));
    const int x = SlotBorder + SlotStep * flashedSlot, y = SlotBorder;
    fill(x, y, x + IconSize, y + IconSize, (alpha << 24) | 0xffffff);
    glEnable2(GL_BLEND);
}

void Hotbar::renderChosenFrame() {
    const int slot = minecraft->player->inventory->selected;
    const IntRectangle area(SlotStep * slot, 0, SlotStep + 2, Height);
    const int color = isHeldToDrop() && slot == heldSlot ? ControlColors::DropSlot : Colors::White;
    const auto part = [color](int shift) { return (color >> shift & 0xff) / 255.0f; };
    glColor4f2(part(16), part(8), part(0), part(24));
    Frames::draw(minecraft, NewFrames::Chosen, area.inset(-1));
    glColor4f2(1.f, 1.f, 1.f, 1.f);
}

void Hotbar::renderItems() {
    Inventory* inventory = minecraft->player->inventory;
    const float left = SlotBorder, top = SlotBorder;
    const int count = getItemSlots();

    std::vector<ItemRenderer::GuiItem> icons;
    for (int slot = 0; slot < count; ++slot)
        icons.emplace_back(inventory->getItem(slot), left + SlotStep * slot, top);
    ItemRenderer::renderGuiItems(minecraft->textures, icons);

    glDisable2(GL_DEPTH_TEST);
    glDisable2(GL_TEXTURE_2D);
    Tesselator& t = Tesselator::instance;
    t.beginOverride();
    for (int slot = 0; slot < count; ++slot)
        ItemRenderer::renderGuiItemDecorations(inventory->getItem(slot), left + SlotStep * slot, top);
    t.endOverrideAndDraw();
    glEnable2(GL_TEXTURE_2D);

    if (minecraft->gameMode->isSurvivalType()) {
        t.beginOverride();
        for (int slot = 0; slot < count; ++slot)
            if (const ItemInstance* item = inventory->getItem(slot))
                SmallText::drawCount(*minecraft->font, item->count, left + SlotStep * slot + 1, top + 0.5f);
        t.endOverrideAndDraw();
    }
    glEnable2(GL_DEPTH_TEST);
}

void Hotbar::renderItemName() {
    ItemInstance* item = minecraft->player->inventory->getSelected();
    if (!item || nameSeconds >= NameSeconds) return;
    const float share = Mth::Min(1.0f, (NameSeconds - nameSeconds) / NameFadeSeconds);
    const float opacity = share * share * (3 - 2 * share);

    Font* font = minecraft->font;
    const std::string name = item->getName();
    const int x = (minecraft->width - Gui::scale.value * font->width(name)) / 2;
    glEnable2(GL_BLEND);
    font->drawShadow(
        name, Gui::scale.toGui((float)x), Gui::scale.toGui((float)getBounds().y) - 19,
        Colors::withOpacity(Colors::ItemName, opacity)
    );
}
