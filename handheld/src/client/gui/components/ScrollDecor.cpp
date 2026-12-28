#include "ScrollDecor.h"
#include "ScrollListLayout.h"
#include "../IntRectangle.h"
#include "../Gui.h"
#include "../style/Colors.h"
#include "../../renderer/gles.h"
#include "../../../util/Mth.h"
#include <cmath>

constexpr int EdgeHeight = 20;
constexpr float RestingBrightness = 0.4f;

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

void ScrollDecor::drawBar(int right, int top, int height, int contentHeight, float hiddenAbove, float brightness) {
    const auto bar = ScrollListLayout::placeBar(height, contentHeight, hiddenAbove);
    const int alpha = (int)(255 * Mth::clamp(brightness, RestingBrightness, 1.0f));
    const float y = Gui::scale.align(top + bar.y);
    fill((float)(right - ScrollListLayout::BarWidth), y, (float)right, y + bar.height, (alpha << 24) | 0xffffff);
}

void ScrollDecor::drawPageEdges(const IntRectangle& area, float hiddenAbove, float hiddenBelow) {
    constexpr int Height = 16;
    constexpr float Deepest = 0.88f;
    const float above = Mth::clamp(hiddenAbove / Height, 0.0f, 1.0f);
    const float below = Mth::clamp(hiddenBelow / Height, 0.0f, 1.0f);
    for (int i = 0; i < Height; ++i) {
        const float depth = Deepest * std::pow(1 - i / (float)Height, 1.4f);
        fill(area.x, area.y + i, area.right(), area.y + i + 1, Colors::withOpacity(Colors::ListShadow, depth * above));
        const int bottom = area.bottom() - i;
        fill(area.x, bottom - 1, area.right(), bottom, Colors::withOpacity(Colors::ListShadow, depth * below));
    }
}

void ScrollDecor::drawPageBar(const IntRectangle& area, int contentHeight, float hiddenAbove) {
    constexpr int Margin = 3;
    const IntRectangle track(
        area.right() - Margin - ScrollListLayout::BarWidth, area.y + Margin, ScrollListLayout::BarWidth,
        area.h - 2 * Margin
    );
    const auto bar = ScrollListLayout::placeBar(area.h, contentHeight, hiddenAbove, Margin);
    drawTrackedBar(track, bar, area.y, ControlColors::Track, ControlColors::Thumb);
}

void ScrollDecor::drawFramedBar(
    int right, int top, int height, int contentHeight, float hiddenAbove, float brightness
) {
    using namespace ScrollListLayout;
    const IntRectangle track(right - BarWidth, top + BarMargin, BarWidth, height - 2 * BarMargin);
    const float share = Mth::clamp((brightness - RestingBrightness) / (1 - RestingBrightness), 0.0f, 1.0f);
    const auto mix = [share](int shift) {
        const int quiet = ControlColors::ContainerThumb >> shift & 0xff, bright = ControlColors::Thumb >> shift & 0xff;
        return (int)(quiet + (bright - quiet) * share) << shift;
    };
    const int color = 0xff000000 | mix(16) | mix(8) | mix(0);
    drawTrackedBar(track, placeBar(height, contentHeight, hiddenAbove), top, ControlColors::ContainerTrack, color);
}

void ScrollDecor::drawChatBar(const IntRectangle& way, int areaHeight, int contentHeight, float hiddenAbove) {
    const auto bar = ScrollListLayout::placeOnTrack(way.h, areaHeight, contentHeight, hiddenAbove);
    const float top = Gui::scale.align(way.y + bar.y);
    fill((float)way.x, top, (float)way.right(), top + bar.height, ControlColors::ChatThumb);
}

void ScrollDecor::drawTrackedBar(
    const IntRectangle& track, const ScrollListLayout::Bar& bar, int areaTop, int trackColor, int color
) {
    fill(track, trackColor);
    const float top = Gui::scale.align(areaTop + bar.y);
    fill((float)track.x, top, (float)track.right(), top + bar.height, color);
}
