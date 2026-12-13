#include "InventoryPage.h"
#include "../../components/FrameSprites.h"
#include "../../components/NinePatch.h"

static const int Border = 1; // of the frame
static const int GridMargin = 4;

InventoryPage::InventoryPage(Minecraft* minecraft)
:	minecraft(minecraft),
	frame(NinePatchFactory(minecraft->textures, "gui/spritesheet.png").createSymmetrical(FrameSprites::Well, 2, 2))
{
}

InventoryPage::~InventoryPage() = default;

int InventoryPage::fitGrid(int available)
{
	return Touch::InventoryPane::fitWidth(available - 2 * Border, GridMargin) + 2 * Border;
}

IntRectangle InventoryPage::getInside(const IntRectangle& well)
{
	return IntRectangle(well.x + Border, well.y + Border, well.w - 2 * Border, well.h - 2 * Border);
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
