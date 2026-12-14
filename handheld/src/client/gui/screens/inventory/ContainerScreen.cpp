#include "ContainerScreen.h"
#include "../../components/buttons/HeaderButton.h"
#include "../../style/Frames.h"
#include "../../../Minecraft.h"
#include "../../../player/LocalPlayer.h"
#include "../../../../platform/input/Keyboard.h"
#include "../../../../platform/input/Mouse.h"
#include "../../../../util/Mth.h"
#include "../../../../world/inventory/BaseContainerMenu.h"
#include "../../../../world/item/ItemInstance.h"

static const int MinChargeMs = 200;

ContainerScreen::ContainerScreen(BaseContainerMenu* menu)
:	menu(menu),
	closeButton(Icons::Close, HeaderButton::Height, HeaderButton::Height),
	heldShare(0)
{
	closeButton.onClick = [this] { minecraft->player->closeContainer(); };
	buttons.push_back(&closeButton);
}

ContainerScreen::~ContainerScreen()
{
	delete menu;
}

void ContainerScreen::init()
{
	minecraft->player->containerMenu = menu;
	menu->onOpened();
}

void ContainerScreen::tick()
{
	for (InventoryPane* pane : getPanes()) pane->tick();
	if (!minecraft->player->isAlive() || minecraft->player->removed)
		minecraft->player->closeContainer();
}

void ContainerScreen::render(int xm, int ym, float a)
{
	glDisable2(GL_DEPTH_TEST);
	Frames::draw(minecraft, Frames::Background, IntRectangle(0, 0, width, height));
	glEnable2(GL_ALPHA_TEST);
	for (HeaderBar* header : headers) header->render(minecraft, xm, ym);
	super::render(xm, ym, a);

	for (InventoryPane* pane : getPanes()) renderPane(*pane, xm, ym, a);
	glEnable2(GL_BLEND);
	renderContent();

	const ItemInstance* hovered = getHoveredItem();
	if (hovered && !hovered->isNull()) nameTag.render(minecraft, hovered->getName());
	glDisable2(GL_BLEND);
	glEnable2(GL_DEPTH_TEST);
}

void ContainerScreen::renderPane(InventoryPane& pane, int xm, int ym, float a)
{
	int index, heldMs;
	heldShare = 0;
	pane.markerIndex = -1;
	if (pane.queryHoldTime(&index, &heldMs) && isAllowed(index)) {
		const ItemInstance* item = getItems(&pane)[index];
		if (item && item->count > 1) {
			heldShare = Mth::clamp((heldMs - MinChargeMs) / (700.0f + 10 * item->count), 0.0f, 1.0f);
			pane.markerIndex = index;
			pane.markerShare = heldShare;
			if (heldShare == 1) moveItem(&pane, index, item->count);
		}
	}
	Frames::draw(minecraft, Frames::Well, pane.rect.inset(-Frames::Border));
	pane.render(xm, ym, a);
}

bool ContainerScreen::addItem(const InventoryPane* pane, int index)
{
	const ItemInstance* item = getItems(pane)[index];
	return item && moveItem(pane, index, Mth::Max(1, (int)(item->count * heldShare)));
}

const ItemInstance* ContainerScreen::getHoveredItem()
{
	for (InventoryPane* pane : getPanes()) {
		const int index = pane->getHoveredIndex();
		if (index >= 0) return getItems(pane)[index];
	}
	return nullptr;
}

void ContainerScreen::mouseClicked(int x, int y, int buttonNum)
{
	super::mouseClicked(x, y, buttonNum);
	if (buttonNum != MouseAction::ACTION_RIGHT) return;
	for (InventoryPane* pane : getPanes()) {
		const int index = pane->getItemIndexAt((float)x, (float)y);
		const ItemInstance* item = index >= 0 && isAllowed(index) ? getItems(pane)[index] : nullptr;
		if (item) moveItem(pane, index, item->count);
	}
}

void ContainerScreen::mouseScrolled(int x, int y, int scrollDelta)
{
	for (InventoryPane* pane : getPanes()) {
		if (pane->rect.contains(x, y))
			pane->scrollBy(0, (float)(GridLayout::CellSize * scrollDelta));
	}
}

void ContainerScreen::keyPressed(int key)
{
	if (key == Keyboard::KEY_ESCAPE || key == Keyboard::KEY_E)
		minecraft->player->closeContainer();
	else
		super::keyPressed(key);
}
