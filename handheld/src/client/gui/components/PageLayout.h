#pragma once

#include "../IntRectangle.h"

// A page with a header, sometimes with a column of categories, and a list down to the bottom of the screen
namespace PageLayout {

constexpr int HeaderHeight = 27; // with the dark line under it
constexpr int ColumnWidth = 39;  // with the line between it and the list
constexpr int EndSpace = 3;     // above the first row and under the last one, a point more next to a plate
constexpr int OptionInset = 8;  // of an option in a section and of the content of a group
constexpr int NestedInset = 18; // of the names of the options in a group
constexpr int EdgeWidth = 2;    // of the plate of a group, an option under the mouse does not cover it
constexpr int HoverSpace = 3;   // from the ground of an option under the mouse to its text

// The ground of an option under the mouse. Without insets it is wider than the row: the text does not touch its edge
inline IntRectangle hoverGround(const IntRectangle& row, int leftInset, int rightInset) {
    const auto edge = [](int inset) { return inset - HoverSpace < EdgeWidth ? inset - HoverSpace : EdgeWidth; };
    return {row.x + edge(leftInset), row.y, row.w - edge(leftInset) - edge(rightInset), row.h};
}

// The space next to the rows and the most width that they take
struct Margins {
    int left, right, widest;
};
constexpr Margins BesideColumn = {5, 11, 340};
constexpr Margins Form = {10, 10, 300};
constexpr Margins Worlds = {8, 8, 340};

struct Layout {
    IntRectangle header;
    IntRectangle column; // without a width when there is none
    IntRectangle list;   // the whole darkened area
    int rowsX, rowsWidth;
};

// Rows that do not fill the list stand in its middle
inline Layout calculate(int width, int height, bool hasColumn, const Margins& margins) {
    const int left = hasColumn ? ColumnWidth : 0;
    const int space = width - left - margins.left - margins.right;
    const int rows = space < margins.widest ? space : margins.widest;
    return {
        {0, 0, width, HeaderHeight},
        {0, HeaderHeight, hasColumn ? ColumnWidth : 0, height - HeaderHeight},
        {left, HeaderHeight, width - left, height - HeaderHeight},
        left + margins.left + (space - rows) / 2,
        rows
    };
}

} // namespace PageLayout
