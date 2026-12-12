#include "PackedScrollContainer.h"
#include "PackedScrollLayout.h"
#include "ScrollingPane.h"
#include "../Gui.h"
#include "../../Minecraft.h"
#include "../../renderer/gles.h"

PackedScrollContainer::PackedScrollContainer() : GuiElementContainer(true, true) {}
PackedScrollContainer::~PackedScrollContainer() = default;

void PackedScrollContainer::setupPositions() {
	const int previous = pane ? int(pane->getContentOffset().y) : 0;
	pane.reset();
	int total = 0;
	for (auto* child : children)
		total += child->height;
	if (width > 0 && height > 0 && total > height) {
		// The pane supplies drag inertia and bounce. Children have their own
		// hit regions, so its grid only describes the full content extent.
		pane.reset(new ScrollingPane(SF_LockX | SF_ShowScrollbar | SF_NoHoldSelect,
			IntRectangle(x, y, width, height), IntRectangle(0, 0, width, total),
			1, 1, Gui::GuiScale));
		if (previous != 0) scrollBy(previous);
	}
	positionChildren();
}

void PackedScrollContainer::positionChildren() {
	int top = y + (pane ? int(pane->getContentOffset().y) : 0);
	for (auto* child : children) {
		child->x = x;
		child->y = top;
		child->width = width;
		child->setupPositions();
		top += child->height;
	}
}

GuiElement* PackedScrollContainer::childAt(int mx, int my) {
	if (!pointInside(mx, my)) return nullptr;
	for (auto* child : children)
		if (child->visible && child->active && child->pointInside(mx, my))
			return child;
	return nullptr;
}

void PackedScrollContainer::scrollViewTo(const GuiElement& child) {
	scrollBy(PackedScrollLayout::reveal(y, height, child.y, child.height));
}

void PackedScrollContainer::scrollBy(int pixels) {
	if (!scrollInputEnabled || !pane || pixels == 0) return;
	pane->scrollBy(0, (float)pixels);
	indicatorTicks = 8;
	positionChildren();
}

void PackedScrollContainer::tick(Minecraft* mc) {
	if (pane) {
		if (indicatorTicks > 0 && --indicatorTicks == 0)
			pane->fadeScrollIndicators();
		pane->tick();
	}
	GuiElementContainer::tick(mc);
}

void PackedScrollContainer::render(Minecraft* mc, int mx, int my) {
	if (!visible || width <= 0 || height <= 0) return;
	GuiElement::render(mc, mx, my);
	if (pane && scrollInputEnabled) {
		pane->render(mx, my, 1.f);
		positionChildren();
	}

	glEnable2(GL_SCISSOR_TEST);
	mc->gui.setScissorRect(IntRectangle(x, y, width + 1, height));
	for (auto* child : children)
		if (child->visible && child->y < y + height && child->y + child->height > y)
			child->render(mc, mx, my);
	if (pane) {
		const ScrollBar& bar = pane->getVerticalScrollBar();
		if (bar.alpha > 0) {
			const unsigned alpha = (unsigned)(255.f * bar.alpha);
			fill(bar.x, bar.y + 2, bar.x + bar.w, bar.y + bar.h + 2, (alpha << 24) | 0xffffff);
		}
	}
	glDisable2(GL_SCISSOR_TEST);
}
