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
	closeButton(Icons::Close, HeaderButton::Height, HeaderButton::Height)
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

	for (InventoryPane* pane : getPanes()) renderPane(*pane, xm, ym);
	glEnable2(GL_BLEND);
	renderContent();

	const ItemInstance* hovered = getHoveredItem();
	if (hovered && !hovered->isNull()) nameTag.render(minecraft, hovered->getName());
	glDisable2(GL_BLEND);
	glEnable2(GL_DEPTH_TEST);
}

void ContainerScreen::renderPane(InventoryPane& pane, int xm, int ym)
{
	const int index = pane.getHeldIndex();
	pane.markerIndex = -1;
	pane.markerShare = 0;
	if (index >= 0 && isAllowed(index)) {
		const ItemInstance* item = getItem(&pane, index);
		if (item && item->count > 1) {
			pane.markerShare = Mth::clamp((pane.getHeldMs() - MinChargeMs) / (700.0f + 10 * item->count), 0.0f, 1.0f);
			pane.markerIndex = index;
			if (pane.markerShare == 1) moveItem(&pane, index, item->count);
		}
	}
	pane.render(minecraft, xm, ym);
}

bool ContainerScreen::addItem(const InventoryPane* pane, int index)
{
	const ItemInstance* item = getItem(pane, index);
	return item && moveItem(pane, index, Mth::Max(1, (int)(item->count * pane->markerShare)));
}

const ItemInstance* ContainerScreen::getHoveredItem()
{
	for (InventoryPane* pane : getPanes()) {
		const int index = pane->getHoveredIndex();
		if (index >= 0) return getItem(pane, index);
	}
	return nullptr;
}

void ContainerScreen::mouseClicked(const MouseAction& event)
{
	const int x = Gui::scale.pixelAt(event.x), y = Gui::scale.pixelAt(event.y);
	super::mouseClicked(event);
	if (event.action == MouseAction::ACTION_LEFT)
		for (InventoryPane* pane : getPanes()) pane->press(x, y);
	if (event.action != MouseAction::ACTION_RIGHT) return;
	for (InventoryPane* pane : getPanes()) {
		const int index = pane->getIndexAt(x, y);
		const ItemInstance* item = index >= 0 && isAllowed(index) ? getItem(pane, index) : nullptr;
		if (item) moveItem(pane, index, item->count);
	}
}

void ContainerScreen::mouseReleased(const MouseAction& event)
{
	const int x = Gui::scale.pixelAt(event.x), y = Gui::scale.pixelAt(event.y);
	super::mouseReleased(event);
	if (event.action == MouseAction::ACTION_LEFT)
		for (InventoryPane* pane : getPanes()) pane->release(x, y);
}

void ContainerScreen::mouseScrolled(int x, int y, int scrollDelta)
{
	for (InventoryPane* pane : getPanes()) {
		if (pane->getFrame().contains(x, y))
			pane->scrollBy((float)(GridLayout::CellSize * scrollDelta));
	}
}

void ContainerScreen::keyPressed(int key)
{
	if (key == Keyboard::KEY_ESCAPE || key == Keyboard::KEY_E)
		minecraft->player->closeContainer();
	else
		super::keyPressed(key);
}
