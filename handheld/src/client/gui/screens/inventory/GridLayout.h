#pragma once

#include "../../components/ScrollListLayout.h"
#include "../../style/Frames.h"
#include "../../GuiScale.h"

// A framed list with cells for items
namespace GridLayout {

constexpr int CellSize = 26;
constexpr int Margin = ScrollListLayout::BarSpace; // around the cells, the bar is in the right one

// The width of a frame that cells fill without a gap
constexpr int fitWidth(int available) {
    return (available - 2 * (Frames::Border + Margin)) / CellSize * CellSize + 2 * (Frames::Border + Margin);
}

constexpr IntRectangle placeCells(const IntRectangle& frame) {
    return frame.inset(Frames::Border + Margin);
}

struct CellPosition {
    float x, y;
};

// The cell at a point of the screen, -1 outside the cells
inline int indexAt(const IntRectangle& area, int columns, int count, float offset, GuiScale scale, float x, float y) {
    if (x < area.x || x >= area.right() || y < area.y || y >= area.bottom()) return -1;
    // The pointer and the top of the first row both lie on window pixels
    const float top = scale.align(area.y - offset);
    if (y < top) return -1;
    const int row = (int)scale.align(y - top) / CellSize;
    const int column = (int)(x - area.x) / CellSize;
    const int index = row * columns + column;
    return column < columns && index < count ? index : -1;
}

} // namespace GridLayout
