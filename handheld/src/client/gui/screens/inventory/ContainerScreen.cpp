#include "ContainerScreen.h"
#include "../../components/NinePatch.h"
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
	closeButton(-1, ""),
	heldShare(0)
{
}

ContainerScreen::~ContainerScreen()
{
	delete menu;
}

void ContainerScreen::init()
{
	minecraft->player->containerMenu = menu;
	menu->onOpened();

	ImageDef cross;
	cross.name = "gui/spritesheet.png";
	cross.y = 1;
	cross.width = cross.height = 18;
	cross.setSrc(IntRectangle(60, 0, 18, 18));
	closeButton.setImageDef(cross, true);
	closeButton.scaleWhenPressed = false;
	closeButton.width = closeButton.height = 19;
	buttons.push_back(&closeButton);

	NinePatchFactory atlas(minecraft->textures, "gui/spritesheet.png");
	background.reset(atlas.createSymmetrical(IntRectangle(0, 0, 16, 16), 4, 4));
	paneFrame.reset(atlas.createSymmetrical(IntRectangle(28, 42, 4, 4), 1, 1)->exclude(4));
	nameTag.init(minecraft);
}

void ContainerScreen::setupPositions()
{
	closeButton.x = width - closeButton.width;
	closeButton.y = 0;
	background->setSize((float)width, (float)height);
}

void ContainerScreen::tick()
{
	for (Touch::InventoryPane* pane : getPanes()) pane->tick();
	if (!minecraft->player->isAlive() || minecraft->player->removed)
		minecraft->player->closeContainer();
}

void ContainerScreen::render(int xm, int ym, float a)
{
	glDisable2(GL_DEPTH_TEST);
	background->draw(Tesselator::instance, 0, 0);
	glEnable2(GL_ALPHA_TEST);
	super::render(xm, ym, a);

	for (Touch::InventoryPane* pane : getPanes()) renderPane(*pane, xm, ym, a);
	glEnable2(GL_BLEND);
	renderContent();

	const ItemInstance* hovered = getHoveredItem();
	if (hovered && !hovered->isNull()) nameTag.render(hovered->getName(), width);
	glDisable2(GL_BLEND);
	glEnable2(GL_DEPTH_TEST);
}

void ContainerScreen::renderPane(Touch::InventoryPane& pane, int xm, int ym, float a)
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
	pane.render(xm, ym, a);
	paneFrame->setSize(pane.rect.w + 2.0f, pane.rect.h + 2.0f);
	paneFrame->draw(Tesselator::instance, pane.rect.x - 1.0f, pane.rect.y - 1.0f);
}

bool ContainerScreen::addItem(const Touch::InventoryPane* pane, int index)
{
	const ItemInstance* item = getItems(pane)[index];
	return item && moveItem(pane, index, Mth::Max(1, (int)(item->count * heldShare)));
}

const ItemInstance* ContainerScreen::getHoveredItem()
{
	for (Touch::InventoryPane* pane : getPanes()) {
		const int index = pane->getHoveredIndex();
		if (index >= 0) return getItems(pane)[index];
	}
	return nullptr;
}

void ContainerScreen::mouseClicked(int x, int y, int buttonNum)
{
	super::mouseClicked(x, y, buttonNum);
	if (buttonNum != MouseAction::ACTION_RIGHT) return;
	for (Touch::InventoryPane* pane : getPanes()) {
		const int index = pane->getItemIndexAt((float)x, (float)y);
		const ItemInstance* item = index >= 0 && isAllowed(index) ? getItems(pane)[index] : nullptr;
		if (item) moveItem(pane, index, item->count);
	}
}

void ContainerScreen::mouseScrolled(int x, int y, int scrollDelta)
{
	for (Touch::InventoryPane* pane : getPanes()) {
		const IntRectangle& rect = pane->rect;
		if (x >= rect.x && x < rect.x + rect.w && y >= rect.y && y < rect.y + rect.h)
			pane->scrollBy(0, (float)(Touch::InventoryPane::CellSize * scrollDelta));
	}
}

void ContainerScreen::keyPressed(int key)
{
	if (key == Keyboard::KEY_ESCAPE || key == Keyboard::KEY_E)
		minecraft->player->closeContainer();
	else
		super::keyPressed(key);
}

void ContainerScreen::buttonClicked(Button* button)
{
	if (button == &closeButton) minecraft->player->closeContainer();
}
