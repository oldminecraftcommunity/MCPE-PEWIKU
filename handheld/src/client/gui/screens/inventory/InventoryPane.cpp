#include "InventoryPane.h"
#include "../../style/ControlState.h"
#include "../../Gui.h"
#include "../../../Minecraft.h"
#include "../../../renderer/entity/ItemRenderer.h"
#include "../../../renderer/Tesselator.h"
#include "../../../renderer/Textures.h"
#include "../../../../world/item/ItemInstance.h"

static const int TouchMargin = 6;       // a drag can start this far above or below the cells
static const float IconOffset = 5;      // of a 16x16 icon in a cell

int InventoryPane::fitWidth(int available, int margin)
{
	return (available - 2 * margin) / CellSize * CellSize + 2 * margin;
}

InventoryPane::InventoryPane(IInventoryPaneCallback* screen, Minecraft* mc, const IntRectangle& area, int numItems, int margin)
:	super(SF_LockX | SF_ShowScrollbar | SF_NoHoldSelect,
		IntRectangle(area.x + margin, area.y + margin, area.w - 2 * margin, area.h - 2 * margin),
		IntRectangle(0, 0, CellSize, CellSize), 0, numItems, Gui::GuiScale),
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
		blit(cell.xf, cell.yf, 200, 46, (float)CellSize, (float)CellSize, 16, 16);
	};
	Tesselator& t = Tesselator::instance;
	glColor4f2(1.0f, 1.0f, 1.0f, 1.0f);
	t.beginOverride();
	for (const GridItem& cell : cells) drawCell(cell);
	mc->textures->loadAndBindTexture("gui/gui.png");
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
			Gui::floorAlignToScreenPixel(cell.xf + IconOffset),
			Gui::floorAlignToScreenPixel(cell.yf + IconOffset), 16.0f, light);
	}
	ItemRenderer::renderGuiItems(mc->textures, icons);
}

void InventoryPane::renderMarker(const std::vector<GridItem>& cells)
{
	for (const GridItem& cell : cells) {
		if (cell.id != markerIndex) continue;
		const float x = Gui::floorAlignToScreenPixel(cell.xf + IconOffset);
		const float y = Gui::floorAlignToScreenPixel(cell.yf);
		fill(x, y, x + 16, y + 2, 0xff606060);
		fill(x, y, x + 16 * markerShare, y + 2, 0xff00ff00);
		glEnable2(GL_BLEND);
	}
}

void InventoryPane::renderCounts(const std::vector<GridItem>& cells, const ItemList& items)
{
	// The numbers are two window pixels per font pixel, whatever the GUI scale is
	const float textScale = 2 * Gui::InvGuiScale;
	const float toText = 0.5f * Gui::GuiScale;
	Tesselator& t = Tesselator::instance;
	t.beginOverride();
	t.scale2d(textScale, textScale);
	for (const GridItem& cell : cells) {
		const ItemInstance* item = items[cell.id];
		if (!item) continue;
		mc->gui.renderSlotText(item,
			Gui::floorAlignToScreenPixel(toText * (cell.xf + IconOffset - 1)),
			Gui::floorAlignToScreenPixel(toText * (cell.yf + IconOffset - 1)), true, true);
	}
	t.resetScale();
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
				Gui::floorAlignToScreenPixel(cell.xf + IconOffset),
				Gui::floorAlignToScreenPixel(cell.yf + IconOffset));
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
