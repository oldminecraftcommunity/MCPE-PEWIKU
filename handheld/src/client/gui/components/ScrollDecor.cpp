#include "ScrollDecor.h"
#include "ScrollListLayout.h"
#include "../IntRectangle.h"
#include "../Gui.h"
#include "../../renderer/gles.h"
#include "../../../util/Mth.h"

static const int EdgeHeight = 20;
static const int BarWidth = 2;
static const float RestingBrightness = 0.4f;

static int getShade(float hiddenHeight) {
	return (int)(0x99 * Mth::clamp(hiddenHeight / EdgeHeight, 0.0f, 1.0f)) << 24;
}

void ScrollDecor::drawEdges(const IntRectangle& area, float hiddenAbove, float hiddenBelow) {
	glEnable2(GL_BLEND);
	fillGradient(area.x, area.y, area.right(), area.y + EdgeHeight, getShade(hiddenAbove), 0);
	fillGradient(area.x, area.bottom() - EdgeHeight, area.right(), area.bottom(), 0, getShade(hiddenBelow));
}

void ScrollDecor::drawBar(const IntRectangle& area, int contentHeight, float hiddenAbove, float brightness) {
	if (contentHeight <= area.h) return;
	const auto bar = ScrollListLayout::placeBar(area.h, contentHeight, hiddenAbove);
	const int alpha = (int)(255 * Mth::clamp(brightness, RestingBrightness, 1.0f));
	const float right = (float)area.right(), top = Gui::scale.align(area.y + bar.y);
	fill(right - BarWidth, top, right, top + bar.height, (alpha << 24) | 0xffffff);
}
