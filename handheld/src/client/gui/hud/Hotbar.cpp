#include "Hotbar.h"
#include "../Gui.h"
#include "../IntRectangle.h"
#include "../Screen.h"
#include "../style/Frames.h"
#include "../style/GuiColors.h"
#include "../style/SmallText.h"
#include "../../IConfigListener.h"
#include "../../Minecraft.h"
#include "../../gamemode/GameMode.h"
#include "../../player/LocalPlayer.h"
#include "../../renderer/Tesselator.h"
#include "../../renderer/Textures.h"
#include "../../renderer/entity/ItemRenderer.h"
#include "../../../platform/input/Mouse.h"
#include "../../../platform/time.h"
#include "../../../util/Mth.h"
#include "../../../world/entity/player/Inventory.h"
#include "../../../world/level/Level.h"

static const int SlotStep = 20, SlotBorder = 3; // the border is between the edge of the bar and an icon
static const int IconSize = 16;
static const int DropTicks = 40, DropDelayTicks = 3; // a click shows no progress
static const int DropColor = 0xa06cc24a;
static const float FlashSeconds = 0.2f;
static const float NameSeconds = 1, NameFadeSeconds = 0.25f;

// Our picture of a bar with one slot: the left edge, the slot and the right edge
static const Sheet& SlotSheet = Sheets::Controls;
static const IntRectangle SlotSprite(100, 16, SlotStep + 2, Hotbar::Height);

Hotbar::Hotbar(Minecraft* minecraft)
:	minecraft(minecraft),
	slots(Inventory::MAX_SELECTION_SIZE),
	nameSeconds(NameSeconds)
{
}

void Hotbar::onConfigChanged(const Config& config) {
	slots = Inventory::MAX_SELECTION_SIZE;
	if (!minecraft->useTouchscreen()) return;

	// The thumbs need this much of the width
	const float freeMillimeters = 80;
	const int fewest = 6, most = 8;
	slots = fewest;
	if (minecraft->options.isJoyTouchArea || config.width <= 480) return;
	while (slots < most) {
		const float space = (float)(config.width - Gui::scale.value * SlotStep * slots);
		if (config.pixelCalc.pixelsToMillimeters(space) < freeMillimeters) break;
		++slots;
	}
}

int Hotbar::getWidth() const {
	return SlotStep * slots + 2;
}

int Hotbar::getLeft() const {
	return Gui::scale.lengthOf(minecraft->width) / 2 - SlotStep / 2 * slots;
}

int Hotbar::getTop() const {
	return Gui::scale.lengthOf(minecraft->height) - Height;
}

int Hotbar::getItemSlots() const {
	return minecraft->useTouchscreen() ? slots - 1 : slots;
}

int Hotbar::getSlotAt(int x, int y) const {
	const IntRectangle area(getLeft() + 1, getTop(), SlotStep * slots, Height);
	const int column = Gui::scale.pixelAt(x);
	return area.contains(column, Gui::scale.pixelAt(y)) ? (column - area.x) / SlotStep : -1;
}

RectangleArea Hotbar::getTouchArea(int edge) const {
	const int margin = 3;
	const float scale = (float)Gui::scale.value;
	const float left = (getLeft() - margin) * scale, right = (getLeft() + getWidth() + margin) * scale;
	return RectangleArea(edge < 0 ? 0 : left, (getTop() - margin) * scale, edge > 0 ? (float)minecraft->width : right, (float)minecraft->height);
}

void Hotbar::click(int x, int y) {
	const int slot = getSlotAt(x, y);
	if (slot < 0) return;
	if (isItemSlot(slot)) {
		minecraft->player->inventory->selectSlot(slot);
		showItemName();
	} else if (minecraft->screen) {
		minecraft->setScreen(NULL);
	} else {
		minecraft->screenChooser.setScreen(SCREEN_INVENTORY);
	}
}

void Hotbar::flash(int slot) {
	flashedSlot = slot;
	flashStart = getTimeS();
}

void Hotbar::drop(int slot) {
	Inventory* inventory = minecraft->player->inventory;
	if (minecraft->isCreativeMode()) inventory->unlinkSlot(slot);
	else inventory->dropSlot(slot, false);
}

void Hotbar::tick() {
	if (nameSeconds < NameSeconds) nameSeconds += 1.0f / SharedConstants::TicksPerSecond;

	const bool isShown = !minecraft->screen || minecraft->screen->hasHotbar();
	int slot = isShown && Mouse::isButtonDown(MouseAction::ACTION_LEFT) ? getSlotAt(Mouse::getX(), Mouse::getY()) : -1;
	if (!isItemSlot(slot) || !minecraft->player->inventory->getItem(slot)) slot = -1;
	heldTicks = slot >= 0 && slot == heldSlot ? heldTicks + 1 : 0;
	heldSlot = slot;
	if (heldTicks < DropTicks) return;

	drop(slot);
	minecraft->level->playSound(minecraft->player, "random.pop", 0.3f, 1);
	heldSlot = -1;
}

bool Hotbar::isHeldToDrop() const {
	return heldSlot >= 0 && heldTicks >= DropDelayTicks;
}

void Hotbar::render(float a, float alpha) {
	glEnable2(GL_BLEND);
	glBlendFunc2(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
	renderSlots(alpha);
	if (isHeldToDrop()) renderDropProgress(a);
	if (flashedSlot >= 0) renderFlash();
	renderChosenFrame();
	renderItems();
}

void Hotbar::renderSlots(float alpha) {
	const float texel = 1.0f / SlotSheet.size;
	const float left = (float)getLeft(), top = (float)getTop(), bottom = top + Height;
	const float v0 = SlotSprite.y * texel, v1 = SlotSprite.bottom() * texel;

	minecraft->textures->loadAndBindTexture(SlotSheet.name);
	glColor4f2(1, 1, 1, alpha);
	Tesselator& t = Tesselator::instance;
	t.begin();
	// From one column of the picture to another
	const auto draw = [&](float x, int from, int to) {
		const float right = x + (to - from), u0 = (SlotSprite.x + from) * texel, u1 = (SlotSprite.x + to) * texel;
		t.vertexUV(x, bottom, 0, u0, v1);
		t.vertexUV(right, bottom, 0, u1, v1);
		t.vertexUV(right, top, 0, u1, v0);
		t.vertexUV(x, top, 0, u0, v0);
	};
	draw(left, 0, 1);
	for (int slot = 0; slot < slots; ++slot) draw(left + 1 + SlotStep * slot, 1, 1 + SlotStep);
	draw(left + 1 + SlotStep * slots, 1 + SlotStep, 2 + SlotStep);
	t.draw();
	glColor4f2(1, 1, 1, 1);

	if (!minecraft->useTouchscreen()) return;
	// Three dots for the inventory
	const float dotsX = left + SlotBorder + SlotStep * (slots - 1) + 2, dotsY = top + SlotBorder + 7;
	for (int dot = 0; dot < 3; ++dot)
		fill(dotsX + 5 * dot, dotsY, dotsX + 5 * dot + 2, dotsY + 2, GuiColors::White);
	glEnable2(GL_BLEND);
}

void Hotbar::renderDropProgress(float a) {
	const float share = Mth::Min(1.0f, (heldTicks + a) / DropTicks);
	const float x = (float)(getLeft() + SlotBorder + SlotStep * heldSlot), bottom = (float)(getTop() + SlotBorder + IconSize);
	fill(x, bottom - IconSize * share, x + IconSize, bottom, DropColor);
	glEnable2(GL_BLEND);
}

void Hotbar::renderFlash() {
	const float since = (float)(getTimeS() - flashStart);
	if (since > FlashSeconds) {
		flashedSlot = -1;
		return;
	}
	const int alpha = (int)(0x51 - 0x50 * Mth::cos(10 * Mth::TWO_PI * since));
	const int x = getLeft() + SlotBorder + SlotStep * flashedSlot, y = getTop() + SlotBorder;
	fill(x, y, x + IconSize, y + IconSize, (alpha << 24) | 0xffffff);
	glEnable2(GL_BLEND);
}

void Hotbar::renderChosenFrame() {
	const int slot = minecraft->player->inventory->selected;
	const IntRectangle area(getLeft() + SlotStep * slot, getTop(), SlotStep + 2, Height);
	if (isHeldToDrop() && slot == heldSlot) glColor4f2(0.45f, 1, 0.35f, 1);
	Frames::draw(minecraft, Frames::Chosen, area.inset(-1));
	glColor4f2(1, 1, 1, 1);
}

void Hotbar::renderItems() {
	Inventory* inventory = minecraft->player->inventory;
	const float left = (float)(getLeft() + SlotBorder), top = (float)(getTop() + SlotBorder);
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
	const int alpha = (int)(255 * share * share * (3 - 2 * share));
	if (alpha <= 0) return;

	Font* font = minecraft->font;
	const std::string name = item->getName();
	const int x = (Gui::scale.lengthOf(minecraft->width) - font->width(name)) / 2;
	glEnable2(GL_BLEND);
	font->drawShadow(name, (float)x, (float)(getTop() - 19), 0xffffff | (alpha << 24));
}
