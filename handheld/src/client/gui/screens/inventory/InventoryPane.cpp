#include "InventoryPane.h"
#include "../../style/ControlState.h"
#include "../../style/Frames.h"
#include "../../style/SmallText.h"
#include "../../Gui.h"
#include "../../../Minecraft.h"
#include "../../../renderer/entity/ItemRenderer.h"
#include "../../../renderer/Tesselator.h"
#include "../../../renderer/Textures.h"
#include "../../../../world/item/ItemInstance.h"

static const int TouchMargin = 6;       // a drag can start this far above or below the cells
static const float IconOffset = 5;      // of a 16x16 icon in a cell

InventoryPane::InventoryPane(IInventoryPaneCallback* screen, Minecraft* mc, const IntRectangle& area, int numItems, int margin)
:	super(SF_LockX | SF_ShowScrollbar | SF_NoHoldSelect,
		area.inset(margin), IntRectangle(0, 0, GridLayout::CellSize, GridLayout::CellSize), 0, numItems),
	rect(area),
	screen(screen),
	mc(mc)
{
	this->area._y0 -= TouchMargin;
	this->area._y1 += TouchMargin;
}

void InventoryPane::renderBatch(std::vector<GridItem>& cells, float alpha)
{
	const ItemList items = screen->getItems(this);
	fill(rect.x, rect.y, rect.x + rect.w, rect.y + rect.h, BackgroundColor);

	glEnable2(GL_SCISSOR_TEST);
	mc->gui.setScissorRect(bbox);
	glDisable2(GL_ALPHA_TEST);
	renderCells(cells, items);
	glEnable2(GL_BLEND);
	renderItems(cells, items);
	renderMarker(cells);
	if (!mc->isCreativeMode()) renderCounts(cells, items);
	renderDamage(cells, items);
	glDisable2(GL_SCISSOR_TEST);

	renderEdgeShade(rect, alwaysShaded);
	renderScrollBar(rect);
}

void InventoryPane::renderCells(const std::vector<GridItem>& cells, const ItemList& items)
{
	const auto drawCell = [&](const GridItem& cell) {
		Frames::draw(mc, Frames::Cell, Gui::scale.align(cell.xf), Gui::scale.align(cell.yf), (float)GridLayout::CellSize, (float)GridLayout::CellSize);
	};
	Tesselator& t = Tesselator::instance;
	glColor4f2(1.0f, 1.0f, 1.0f, 1.0f);
	t.beginOverride();
	for (const GridItem& cell : cells) drawCell(cell);
	t.endOverrideAndDraw();

	for (const GridItem& cell : cells)
		if (cell.id == getHoveredIndex() && items[cell.id] && screen->isAllowed(cell.id))
			drawInState(ControlState::Hovered, [&] { drawCell(cell); });
}

void InventoryPane::renderItems(const std::vector<GridItem>& cells, const ItemList& items)
{
	std::vector<ItemRenderer::GuiItem> icons;
	for (const GridItem& cell : cells) {
		float light = 1;
		if (!screen->isAllowed(cell.id)) light = 0.25f;
		else if (lastItemTicks > 0 && lastItemIndex == cell.id) light -= lastItemTicks * 0.06f;
		icons.emplace_back(items[cell.id],
			Gui::scale.align(cell.xf + IconOffset),
			Gui::scale.align(cell.yf + IconOffset), 16.0f, light);
	}
	ItemRenderer::renderGuiItems(mc->textures, icons);
}

void InventoryPane::renderMarker(const std::vector<GridItem>& cells)
{
	for (const GridItem& cell : cells) {
		if (cell.id != markerIndex) continue;
		const float x = Gui::scale.align(cell.xf + IconOffset);
		const float y = Gui::scale.align(cell.yf);
		fill(x, y, x + 16, y + 2, 0xff606060);
		fill(x, y, x + 16 * markerShare, y + 2, 0xff00ff00);
		glEnable2(GL_BLEND);
	}
}

void InventoryPane::renderCounts(const std::vector<GridItem>& cells, const ItemList& items)
{
	Tesselator& t = Tesselator::instance;
	t.beginOverride();
	for (const GridItem& cell : cells)
		if (const ItemInstance* item = items[cell.id])
			SmallText::drawCount(*mc->font, item->count, cell.xf + IconOffset - 1, cell.yf + IconOffset - 1);
	glEnable2(GL_BLEND);
	t.endOverrideAndDraw();
}

void InventoryPane::renderDamage(const std::vector<GridItem>& cells, const ItemList& items)
{
	Tesselator& t = Tesselator::instance;
	t.beginOverride();
	for (const GridItem& cell : cells) {
		const ItemInstance* item = items[cell.id];
		if (item && !item->isNull())
			ItemRenderer::renderGuiItemDecorations(item,
				Gui::scale.align(cell.xf + IconOffset),
				Gui::scale.align(cell.yf + IconOffset));
	}
	glDisable2(GL_TEXTURE_2D);
	t.endOverrideAndDraw();
	glEnable2(GL_TEXTURE_2D);
}

bool InventoryPane::onSelect(int gridId, bool selected)
{
	if (screen->isAllowed(gridId) && screen->addItem(this, gridId)) {
		lastItemIndex = gridId;
		lastItemTicks = 7;
	}
	return false;
}

void InventoryPane::tick()
{
	--lastItemTicks;
	super::tick();
}
