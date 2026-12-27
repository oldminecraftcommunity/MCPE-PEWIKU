#pragma once

#include "../IntRectangle.h"

// A page with a header, sometimes with a column of categories, and a list down to the bottom of the screen
namespace PageLayout {

constexpr int HeaderHeight = 27; // with the dark line under it
constexpr int ColumnWidth = 38;
constexpr int SideLine = 1;     // between the column and the list
constexpr int EndSpace = 3;     // above the first row and under the last one, a point more next to a plate
constexpr int OptionInset = 8;  // of an option in a section and of the content of a group
constexpr int NestedInset = 18; // of the names of the options in a group
constexpr int EdgeWidth = 2;    // of the plate of a group, an option under the mouse does not cover it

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
    const int left = hasColumn ? ColumnWidth + SideLine : 0;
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
