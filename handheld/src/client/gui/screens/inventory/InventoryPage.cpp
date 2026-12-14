#include "InventoryPage.h"
#include "../../style/Frames.h"

InventoryPage::InventoryPage(Minecraft* minecraft)
:	minecraft(minecraft)
{
}

void InventoryPage::renderWell(const IntRectangle& well)
{
	Frames::draw(minecraft, Frames::Well, well);
}

std::unique_ptr<InventoryPane> InventoryPage::createGrid(IInventoryPaneCallback* callback, const IntRectangle& well, int numItems)
{
	std::unique_ptr<InventoryPane> grid(new InventoryPane(callback, minecraft, well.inset(Frames::Border), numItems, GridLayout::Margin));
	grid->alwaysShaded = false;
	return grid;
}
