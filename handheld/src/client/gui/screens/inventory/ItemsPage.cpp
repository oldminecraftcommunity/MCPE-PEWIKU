#include "ItemsPage.h"
#include "../../../Minecraft.h"
#include "../../../player/LocalPlayer.h"
#include "../../../sound/SoundEngine.h"
#include "../../../../world/entity/player/Inventory.h"

ItemsPage::ItemsPage(Minecraft* minecraft, const std::vector<int>& slots)
:	InventoryPage(minecraft),
	slots(slots)
{
}

void ItemsPage::setupPositions(const IntRectangle& area)
{
	pane.reset(new InventoryPane(this, minecraft, area, (int)slots.size()));
}

void ItemsPage::tick()
{
	pane->tick();
}

void ItemsPage::render(int xm, int ym, float a)
{
	pane->render(xm, ym);
}

void ItemsPage::scrollBy(float distance)
{
	pane->scrollBy(distance);
}

HoveredItem ItemsPage::getHoveredItem()
{
	const int index = pane->getHoveredIndex();
	if (index < 0) return HoveredItem();
	return HoveredItem(minecraft->player->inventory->getItem(slots[index]), slots[index]);
}

bool ItemsPage::addItem(const InventoryPane* pane, int index)
{
	Inventory* inventory = minecraft->player->inventory;
	inventory->moveToHotbar(inventory->selected, slots[index]);
	minecraft->soundEngine->playUI("random.pop2", 1.0f, 0.3f);
	minecraft->gui.flashSlot(inventory->selected);
	minecraft->gui.showSelectedItemName();
	return true;
}

bool ItemsPage::isAllowed(int index)
{
	return minecraft->player->inventory->getItem(slots[index]) != nullptr;
}

std::vector<const ItemInstance*> ItemsPage::getItems(const InventoryPane* pane)
{
	std::vector<const ItemInstance*> items;
	for (int slot : slots)
		items.push_back(minecraft->player->inventory->getItem(slot));
	return items;
}
