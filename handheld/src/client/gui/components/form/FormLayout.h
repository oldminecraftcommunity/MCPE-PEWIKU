#pragma once

#include "../ScrollListLayout.h"
#include "../../IntRectangle.h"

// A centred column of rows with the scroll bar next to it
namespace FormLayout {

constexpr int EndSpace = 8; // above the first row and under the last one
constexpr int RowGap = 7;

// The area takes the space of the bar too, so the column itself stays in the middle
inline IntRectangle placeList(int left, int width, int top, int bottom, int maxColumn, int sideMargin) {
    const int available = width - 2 * sideMargin;
    const int column = available < maxColumn ? available : maxColumn;
    return {left + (width - column) / 2, top, column + ScrollListLayout::BarSpace, bottom - top};
}

} // namespace FormLayout
