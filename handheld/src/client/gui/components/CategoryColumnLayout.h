#pragma once

#include "../IntRectangle.h"

// The categories next to a list, one under another
namespace CategoryColumnLayout {

constexpr int Step = 31;
constexpr int CellSize = 22, CellX = 8;
constexpr int TabX = 4, TabMargin = 3; // above and under the cell
constexpr int TabHeight = CellSize + 2 * TabMargin;

struct Layout {
    IntRectangle area;
    int step;

    IntRectangle cell(int index) const {
        return {area.x + CellX, area.y + TabMargin + step * index, CellSize, CellSize};
    }
    // What a finger can press
    IntRectangle button(int index) const { return {area.x, area.y + step * index, area.w, step}; }
    // The chosen one is open to the list, over the line between them
    IntRectangle tab(int index) const { return {area.x + TabX, area.y + step * index, area.w + 1 - TabX, TabHeight}; }
};

// On a low screen the categories come closer to each other
inline Layout calculate(const IntRectangle& area, int count) {
    const int fitting = count > 1 ? (area.h - TabHeight) / (count - 1) : Step;
    return {area, fitting < Step ? fitting : Step};
}

} // namespace CategoryColumnLayout
