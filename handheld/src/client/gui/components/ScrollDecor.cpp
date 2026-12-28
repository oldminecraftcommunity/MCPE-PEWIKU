#include "ScrollDecor.h"
#include "ScrollListLayout.h"
#include "../IntRectangle.h"
#include "../Gui.h"
#include "../style/Colors.h"
#include "../../renderer/gles.h"
#include "../../../util/Mth.h"

constexpr int EdgeHeight = 20;

void ScrollDecor::drawEdges(const IntRectangle& area, float hiddenAbove, float hiddenBelow) {
    drawEdges(area, hiddenAbove, hiddenBelow, area);
}

void ScrollDecor::drawEdges(const IntRectangle& area, float hiddenAbove, float hiddenBelow, const IntRectangle& part) {
    glEnable2(GL_BLEND);
    drawEdge(part, area.y, area.y + EdgeHeight, hiddenAbove);
    drawEdge(part, area.bottom(), area.bottom() - EdgeHeight, hiddenBelow);
}

void ScrollDecor::drawEdge(const IntRectangle& part, int edge, int end, float hiddenHeight) {
    const int top = Mth::Max(part.y, Mth::Min(edge, end)), bottom = Mth::Min(part.bottom(), Mth::Max(edge, end));
    if (top >= bottom) return;
    const float deepest = 0x99 * Mth::clamp(hiddenHeight / EdgeHeight, 0.0f, 1.0f);
    const auto shadeAt = [&](int y) { return (int)(deepest * (end - y) / (end - edge)) << 24; };
    fillGradient(part.x, top, part.right(), bottom, shadeAt(top), shadeAt(bottom));
}

void ScrollDecor::drawBar(
    const IntRectangle& track, int areaHeight, int contentHeight, float hiddenAbove, float brightness
) {
    const auto bar = ScrollListLayout::placeBar(track.h, areaHeight, contentHeight, hiddenAbove);
    const float top = Gui::scale.align(track.y + bar.y);
    const int color = Colors::mix(ControlColors::RestingThumb, ControlColors::Thumb, brightness);
    fill(track, ControlColors::Track);
    fill((float)track.x, top, (float)track.right(), top + bar.height, color);
}
