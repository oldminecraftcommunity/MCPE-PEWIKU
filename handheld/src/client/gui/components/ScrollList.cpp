#include "ScrollList.h"
#include "ScrollDecor.h"
#include "ScrollListLayout.h"
#include "../Gui.h"
#include "../../Minecraft.h"
#include "../../../platform/input/Mouse.h"
#include "../../../platform/time.h"

void ScrollList::setupPositions() {
	contentHeight = 2 * endSpace - gap;
	for (auto& child : children) {
		if (!child->visible) continue;
		child->width = width - barSpace;
		child->setupPositions();
		contentHeight += child->height + gap;
	}
	scroll.resize(height, contentHeight);
	placeRows();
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

void ScrollList::followPointer() {
	const bool isDown = Mouse::isButtonDown(MouseAction::ACTION_LEFT);
	const float px = Gui::scale.toGui(Mouse::getX()), py = Gui::scale.toGui(Mouse::getY());
	const int64_t now = getTimeMs();
	if (isDown && !wasDown && canDrag && pointInside((int)px, (int)py)) scroll.press(py, now);
	else if (isDown && scroll.isPressed()) scroll.drag(py, now);
	else if (!isDown && scroll.isPressed()) scroll.release(now);
	scroll.update(now);
	wasDown = isDown;
}

void ScrollList::render(Minecraft* minecraft, int xm, int ym) {
	if (width <= 0 || height <= 0) return;
	followPointer();
	if (scroll.canScroll()) placeRows();

	glEnable2(GL_SCISSOR_TEST);
	minecraft->gui.setScissorRect(getArea());
	for (auto& child : children)
		if (child->visible && child->y < y + height && child->y + child->height > y)
			child->render(minecraft, xm, ym);
	glDisable2(GL_SCISSOR_TEST);

	if (!scroll.canScroll()) return;
	ScrollDecor decor;
	if (hasShadedEdges) decor.drawEdges(getArea(), scroll.getOffset(), contentHeight - height - scroll.getOffset());
	decor.drawBar(getArea(), contentHeight, scroll.getOffset(), scroll.getBrightness());
}
