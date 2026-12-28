#include "ScrollDecor.h"
#include "ScrollListLayout.h"
#include "../IntRectangle.h"
#include "../Gui.h"
#include "../style/Colors.h"
#include "../../../util/Mth.h"
#include <cmath>

void ScrollDecor::drawEdges(const IntRectangle& area, float hiddenAbove, float hiddenBelow) {
    drawEdges(area, hiddenAbove, hiddenBelow, area);
}

void ScrollDecor::drawEdges(const IntRectangle& area, float hiddenAbove, float hiddenBelow, const IntRectangle& part) {
    drawEdge(part, area.y, 1, hiddenAbove);
    drawEdge(part, area.bottom(), -1, hiddenBelow);
}

void ScrollDecor::drawEdge(const IntRectangle& part, int edge, int step, float hiddenHeight) {
    constexpr int Height = 16;
    constexpr float Deepest = 0.88f;
    const float seen = Mth::clamp(hiddenHeight / Height, 0.0f, 1.0f);
    if (seen == 0) return;
    for (int i = 0; i < Height; ++i) {
        const int y = step > 0 ? edge + i : edge - i - 1;
        if (y < part.y || y >= part.bottom()) continue;
        const float depth = Deepest * std::pow(1 - i / (float)Height, 1.4f);
        fill(part.x, y, part.right(), y + 1, Colors::withOpacity(Colors::ListShadow, depth * seen));
    }
}

void ScrollDecor::drawTrack(const IntRectangle& track) {
    fill(track, ControlColors::Track);
}

void ScrollDecor::drawBar(
    const IntRectangle& track, int areaHeight, int contentHeight, float hiddenAbove, float brightness
) {
    const auto bar = ScrollListLayout::placeBar(track.h, areaHeight, contentHeight, hiddenAbove);
    const float top = Gui::scale.align(track.y + bar.y);
    const int color = Colors::mix(ControlColors::RestingThumb, ControlColors::Thumb, brightness);
    drawTrack(track);
    fill((float)track.x, top, (float)track.right(), top + bar.height, color);
}
