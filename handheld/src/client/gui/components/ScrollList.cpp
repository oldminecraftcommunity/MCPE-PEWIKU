#include "ScrollList.h"
#include "ScrollDecor.h"
#include "ScrollListLayout.h"
#include "../Gui.h"
#include "../../Minecraft.h"
#include "../../../platform/input/Mouse.h"
#include "../../../platform/time.h"

void ScrollList::setupPositions() {
	measureRows(isFramed ? width : width - ScrollListLayout::BarSpace);
	if (isFramed && contentHeight > height) measureRows(width - ScrollListLayout::BarSpace);
	scroll.resize(height, contentHeight);
	placeRows();
}

void ScrollList::measureRows(int rowWidth) {
	contentHeight = 2 * endSpace - gap;
	for (auto& child : children) {
		if (!child->visible) continue;
		child->width = rowWidth;
		child->setupPositions();
		contentHeight += child->height + gap;
	}
}

void ScrollList::placeRows() {
	int top = y + endSpace - (int)scroll.getOffset();
	for (auto& child : children) {
		if (!child->visible) continue;
		child->x = x;
		child->y = top;
		child->setupPositions();
		top += child->height + gap;
	}
}

GuiControl* ScrollList::controlAt(int px, int py) {
	return pointInside(px, py) ? GuiElementContainer::controlAt(px, py) : nullptr;
}

void ScrollList::scrollTo(const GuiElement& element) {
	scrollBy(ScrollListLayout::reveal(y, height, element.y, element.height));
}

void ScrollList::scrollBy(int pixels) {
	if (pixels == 0 || !scroll.canScroll()) return;
	scroll.scrollBy(-(float)pixels);
	placeRows();
}

void ScrollList::tick(Minecraft* minecraft) {
	scroll.tick();
	GuiElementContainer::tick(minecraft);
}

void ScrollList::press(int px, int py) {
	if (pointInside(px, py)) scroll.press((float)py, getTimeMs());
}

bool ScrollList::release(int py) {
	return scroll.release((float)py, getTimeMs());
}

void ScrollList::render(Minecraft* minecraft, int xm, int ym) {
	if (width <= 0 || height <= 0) return;
	const float offset = scroll.getOffset();
	scroll.update(Gui::scale.toGui(Mouse::getY()), getTimeMs());
	if (scroll.getOffset() != offset) placeRows();

	glEnable2(GL_SCISSOR_TEST);
	minecraft->gui.setScissorRect(getArea());
	for (auto& child : children)
		if (child->visible && child->y < y + height && child->y + child->height > y)
			child->render(minecraft, xm, ym);
	glDisable2(GL_SCISSOR_TEST);

	if (!scroll.canScroll()) return;
	ScrollDecor decor;
	if (hasShadedEdges) decor.drawEdges(getArea(), scroll.getOffset(), contentHeight - height - scroll.getOffset());
	const int barRight = x + width - (isFramed ? ScrollListLayout::BarMargin : 0);
	decor.drawBar(barRight, y, height, contentHeight, scroll.getOffset(), scroll.getBrightness());
}
