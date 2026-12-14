#include "ScrollList.h"
#include "ScrollListLayout.h"
#include "ScrollingPane.h"
#include "../Gui.h"
#include "../../Minecraft.h"
#include "../../../util/Mth.h"

static const float RestingBarAlpha = 0.4f;

ScrollList::ScrollList() = default;
ScrollList::~ScrollList() = default;

void ScrollList::setupPositions() {
	const int previous = pane ? (int)pane->getContentOffset().y : 0;
	pane.reset();
	contentHeight = 2 * endSpace - gap;
	for (auto& child : children) {
		if (!child->visible) continue;
		child->width = width - barSpace;
		child->setupPositions();
		contentHeight += child->height + gap;
	}
	if (width > 0 && height > 0 && contentHeight > height) {
		// The pane only moves the content, so it has one cell of the whole height
		pane.reset(new ScrollingPane(SF_LockX | SF_ShowScrollbar | SF_NoHoldSelect, getArea(), IntRectangle(0, 0, width, contentHeight), 1, 1));
		if (previous != 0) pane->scrollBy(0, (float)previous);
	}
	placeRows();
}

void ScrollList::placeRows() {
	int top = y + endSpace + (pane ? (int)pane->getContentOffset().y : 0);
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
	if (!canScroll || !pane || pixels == 0) return;
	pane->scrollBy(0, (float)pixels);
	placeRows();
}

bool ScrollList::isDragged() const {
	return pane && pane->isDragged();
}

void ScrollList::tick(Minecraft* minecraft) {
	if (pane) pane->tick();
	GuiElementContainer::tick(minecraft);
}

void ScrollList::render(Minecraft* minecraft, int xm, int ym) {
	if (width <= 0 || height <= 0) return;
	if (pane && canScroll) {
		pane->render(xm, ym, 1);
		placeRows();
	}

	glEnable2(GL_SCISSOR_TEST);
	minecraft->gui.setScissorRect(getArea());
	for (auto& child : children)
		if (child->visible && child->y < y + height && child->y + child->height > y)
			child->render(minecraft, xm, ym);
	if (pane) renderBar();
	glDisable2(GL_SCISSOR_TEST);
}

void ScrollList::renderBar() {
	const auto bar = ScrollListLayout::placeBar(height, contentHeight, -pane->getContentOffset().y);
	const int alpha = (int)(255 * Mth::Max(RestingBarAlpha, pane->getVerticalScrollBar().alpha));
	const float right = (float)(x + width), top = Gui::scale.align(y + bar.y);
	fill(right - 2, top, right, top + bar.height, (alpha << 24) | 0xffffff);
}
