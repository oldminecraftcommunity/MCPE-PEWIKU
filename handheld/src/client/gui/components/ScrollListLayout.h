#pragma once

#include "../GuiScale.h"

namespace ScrollListLayout {

// The bar has its own place at the right of the content
constexpr int BarWidth = 2, BarMargin = 2;
constexpr int BarSpace = BarWidth + 2 * BarMargin;

// Rows stand on whole pixels of the interface. The rest of the offset, rounded to window pixels, moves the whole list.
struct RowOffset {
    int whole;
    float shift;

    // The coordinate of the rows under the pointer
    int localY(float pointerY, GuiScale scale) const { return Mth::floor(scale.align(pointerY - shift)); }
};

inline RowOffset rows(float offset, GuiScale scale) {
    const int whole = (int)offset;
    return {whole, scale.align(whole - offset)};
}

// How far the content has to move to show a row, before it stops at the ends
inline int reveal(int top, int height, int childTop, int childHeight) {
    const int margin = 5;
    if (childTop < top + margin) return top + margin - childTop;
    const int bottom = top + height - margin;
    if (childTop + childHeight > bottom) return bottom - childTop - childHeight;
    return 0;
}

struct Bar {
    float y, height; // from the top of the track
};

// The bar shows which part of the content the area has. The offset is the height above the area. Content that is
// pulled over an end presses the bar against this end and makes it shorter.
inline Bar placeOnTrack(int trackHeight, int areaHeight, int contentHeight, float offset) {
    const float minHeight = 12;
    const float track = (float)trackHeight, limit = (float)(contentHeight - areaHeight);
    const float inside = offset < 0 ? 0 : offset > limit ? limit : offset;
    const float pulled = offset < inside ? inside - offset : offset - inside;

    float height = track * areaHeight / contentHeight;
    if (height < minHeight) height = minHeight;
    height -= pulled;
    if (height < BarWidth) height = (float)BarWidth;
    return {(track - height) * inside / limit, height};
}

// The track is as high as the area without the margins. The place is from the top of the area
inline Bar placeBar(int areaHeight, int contentHeight, float offset, int margin = BarMargin) {
    Bar bar = placeOnTrack(areaHeight - 2 * margin, areaHeight, contentHeight, offset);
    bar.y += margin;
    return bar;
}

} // namespace ScrollListLayout
