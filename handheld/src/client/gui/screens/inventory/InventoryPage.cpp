#include "InventoryPage.h"
#include "../../components/NinePatch.h"

static const int SideBorder = 1, TopBorder = 2; // of the frame
static const int GridMargin = 4;

InventoryPage::InventoryPage(Minecraft* minecraft)
:	minecraft(minecraft),
	frame(NinePatchFactory(minecraft->textures, "gui/spritesheet.png").createSymmetrical(IntRectangle(0, 20, 8, 8), 2, 2))
{
}

InventoryPage::~InventoryPage() = default;

int InventoryPage::fitGrid(int available)
{
	return Touch::InventoryPane::fitWidth(available - 2 * SideBorder, GridMargin) + 2 * SideBorder;
}

IntRectangle InventoryPage::getInside(const IntRectangle& well)
{
	return IntRectangle(well.x + SideBorder, well.y + TopBorder, well.w - 2 * SideBorder, well.h - 2 * TopBorder);
}

void InventoryPage::renderWell(const IntRectangle& well)
{
	frame->setSize((float)well.w, (float)well.h);
	frame->draw(Tesselator::instance, (float)well.x, (float)well.y);
}

std::unique_ptr<Touch::InventoryPane> InventoryPage::createGrid(Touch::IInventoryPaneCallback* callback, const IntRectangle& well, int numItems)
{
	std::unique_ptr<Touch::InventoryPane> grid(new Touch::InventoryPane(callback, minecraft, getInside(well), numItems, GridMargin));
	grid->alwaysShaded = false;
	return grid;
}
