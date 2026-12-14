#include "InventoryPane.h"
#include "../../components/ScrollDecor.h"
#include "../../style/ControlState.h"
#include "../../style/Frames.h"
#include "../../style/GuiColors.h"
#include "../../style/SmallText.h"
#include "../../Gui.h"
#include "../../../Minecraft.h"
#include "../../../renderer/entity/ItemRenderer.h"
#include "../../../renderer/Tesselator.h"
#include "../../../renderer/Textures.h"
#include "../../../../platform/input/Mouse.h"
#include "../../../../platform/time.h"
#include "../../../../util/Mth.h"
#include "../../../../world/item/ItemInstance.h"

using GridLayout::CellSize;

static const int TouchMargin = 6; // a drag can start this far above or below the cells
static const float IconOffset = 5; // of a 16x16 icon in a cell
static const int MovedTicks = 7;

InventoryPane::InventoryPane(IInventoryPaneCallback* owner)
:	owner(owner)
{
}

void InventoryPane::setFrame(const IntRectangle& value)
{
	frame = value;
	layout();
}

void InventoryPane::setCount(int value)
{
	count = value;
	layout();
}

void InventoryPane::layout()
{
	area = GridLayout::placeCells(frame);
	columns = Mth::Max(1, area.w / CellSize);
	heldIndex = -1;
	scroll.resize(area.h, getContentHeight());
}

int InventoryPane::getContentHeight() const
{
	return (count + columns - 1) / columns * CellSize;
}

void InventoryPane::tick()
{
	scroll.tick();
	if (movedTicks > 0) --movedTicks;
}

IntRectangle InventoryPane::getCell(int index) const
{
	return IntRectangle(area.x + index % columns * CellSize, area.y + index / columns * CellSize - (int)scroll.getOffset(), CellSize, CellSize);
}

int InventoryPane::getIndexAt(int x, int y) const
{
	if (!area.contains(x, y)) return -1;
	const int index = (y - area.y + (int)scroll.getOffset()) / CellSize * columns + (x - area.x) / CellSize;
	return index >= 0 && index < count ? index : -1;
}

int InventoryPane::getHeldMs() const
{
	return heldIndex < 0 ? 0 : (int)(getTimeMs() - heldSince);
}

void InventoryPane::press(int x, int y)
{
	if (!IntRectangle(area.x, area.y - TouchMargin, area.w, area.h + 2 * TouchMargin).contains(x, y)) return;
	heldSince = getTimeMs();
	heldIndex = getIndexAt(x, y);
	scroll.press((float)y, heldSince);
}

void InventoryPane::release(int x, int y)
{
	const bool wasDragged = scroll.release((float)y, getTimeMs());
	const int index = !wasDragged && getIndexAt(x, y) == heldIndex ? heldIndex : -1;
	heldIndex = -1;
	if (index >= 0 && owner->isAllowed(index) && owner->addItem(this, index)) {
		movedIndex = index;
		movedTicks = MovedTicks;
	}
}

void InventoryPane::followPointer(int x, int y)
{
	scroll.update(Gui::scale.toGui(Mouse::getY()), getTimeMs());
	hoveredIndex = scroll.isDragged() ? -1 : getIndexAt(x, y);
	// A drag or another cell under the pointer ends the hold
	if (hoveredIndex != heldIndex) heldIndex = -1;
}

InventoryPane::Cells InventoryPane::getVisibleCells() const
{
	const std::vector<const ItemInstance*> items = owner->getItems(this);
	Cells cells;
	for (int index = 0; index < count && index < (int)items.size(); ++index) {
		const float x = (float)(area.x + index % columns * CellSize);
		const float y = Gui::scale.align(area.y + index / columns * CellSize - scroll.getOffset());
		if (y + CellSize <= frame.y || y >= frame.bottom()) continue;
		cells.push_back({ index, items[index], x, y, x + IconOffset, y + IconOffset, owner->isAllowed(index) });
	}
	return cells;
}

void InventoryPane::render(Minecraft* minecraft, int xm, int ym)
{
	followPointer(xm, ym);

	const IntRectangle inside = frame.inset(Frames::Border);
	Frames::draw(minecraft, Frames::Well, frame);
	fill(inside.x, inside.y, inside.right(), inside.bottom(), GuiColors::ListBottom);

	const Cells cells = getVisibleCells();
	glEnable2(GL_SCISSOR_TEST);
	minecraft->gui.setScissorRect(inside);
	glDisable2(GL_ALPHA_TEST);
	renderCells(minecraft, cells);
	glEnable2(GL_BLEND);
	renderIcons(minecraft, cells);
	renderMarker(cells);
	if (!minecraft->isCreativeMode()) renderCounts(minecraft, cells);
	renderDamage(cells);
	glDisable2(GL_SCISSOR_TEST);

	if (!scroll.canScroll()) return;
	ScrollDecor decor;
	decor.drawEdges(inside, scroll.getOffset(), getContentHeight() - area.h - scroll.getOffset());
	decor.drawBar(inside.right() - ScrollListLayout::BarMargin, inside.y, inside.h, getContentHeight() + inside.h - area.h,
		scroll.getOffset(), scroll.getBrightness());
}

void InventoryPane::renderCells(Minecraft* minecraft, const Cells& cells)
{
	const auto drawCell = [&](const Cell& cell) {
		Frames::draw(minecraft, Frames::Cell, cell.x, cell.y, (float)CellSize, (float)CellSize);
	};
	Tesselator& t = Tesselator::instance;
	glColor4f2(1, 1, 1, 1);
	t.beginOverride();
	for (const Cell& cell : cells) drawCell(cell);
	t.endOverrideAndDraw();

	for (const Cell& cell : cells)
		if (cell.index == hoveredIndex && cell.item && cell.isAllowed)
			drawInState(ControlState::Hovered, [&] { drawCell(cell); });
}

void InventoryPane::renderIcons(Minecraft* minecraft, const Cells& cells)
{
	std::vector<ItemRenderer::GuiItem> icons;
	for (const Cell& cell : cells) {
		float light = cell.isAllowed ? 1 : 0.25f;
		if (cell.isAllowed && cell.index == movedIndex) light -= movedTicks * 0.06f;
		icons.emplace_back(cell.item, cell.iconX, cell.iconY, 16.0f, light);
	}
	ItemRenderer::renderGuiItems(minecraft->textures, icons);
}

void InventoryPane::renderMarker(const Cells& cells)
{
	for (const Cell& cell : cells) {
		if (cell.index != markerIndex) continue;
		fill(cell.iconX, cell.y, cell.iconX + 16, cell.y + 2, 0xff606060);
		fill(cell.iconX, cell.y, cell.iconX + 16 * markerShare, cell.y + 2, 0xff00ff00);
		glEnable2(GL_BLEND);
	}
}

void InventoryPane::renderCounts(Minecraft* minecraft, const Cells& cells)
{
	Tesselator& t = Tesselator::instance;
	t.beginOverride();
	for (const Cell& cell : cells)
		if (cell.item) SmallText::drawCount(*minecraft->font, cell.item->count, cell.iconX - 1, cell.iconY - 1);
	glEnable2(GL_BLEND);
	t.endOverrideAndDraw();
}

void InventoryPane::renderDamage(const Cells& cells)
{
	Tesselator& t = Tesselator::instance;
	t.beginOverride();
	for (const Cell& cell : cells)
		if (cell.item && !cell.item->isNull())
			ItemRenderer::renderGuiItemDecorations(cell.item, cell.iconX, cell.iconY);
	glDisable2(GL_TEXTURE_2D);
	t.endOverrideAndDraw();
	glEnable2(GL_TEXTURE_2D);
}
