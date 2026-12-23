#include "ScrollDecor.h"
#include "ScrollListLayout.h"
#include "../IntRectangle.h"
#include "../Gui.h"
#include "../../renderer/gles.h"
#include "../../../util/Mth.h"

constexpr int EdgeHeight = 20;
constexpr float RestingBrightness = 0.4f;

static int getShade(float hiddenHeight) {
    return (int)(0x99 * Mth::clamp(hiddenHeight / EdgeHeight, 0.0f, 1.0f)) << 24;
}

void ScrollDecor::drawEdges(const IntRectangle& area, float hiddenAbove, float hiddenBelow) {
    glEnable2(GL_BLEND);
    fillGradient(area.x, area.y, area.right(), area.y + EdgeHeight, getShade(hiddenAbove), 0);
    fillGradient(area.x, area.bottom() - EdgeHeight, area.right(), area.bottom(), 0, getShade(hiddenBelow));
}

void ScrollDecor::drawBar(int right, int top, int height, int contentHeight, float hiddenAbove, float brightness) {
    const auto bar = ScrollListLayout::placeBar(height, contentHeight, hiddenAbove);
    const int alpha = (int)(255 * Mth::clamp(brightness, RestingBrightness, 1.0f));
    const float y = Gui::scale.align(top + bar.y);
    fill((float)(right - ScrollListLayout::BarWidth), y, (float)right, y + bar.height, (alpha << 24) | 0xffffff);
}
