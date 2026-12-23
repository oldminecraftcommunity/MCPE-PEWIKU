#pragma once

#include "../IntRectangle.h"

// A sidebar with buttons of categories next to a list
namespace SidebarLayout {

constexpr int ButtonSize = 28, ButtonStep = 29;
constexpr int Width = ButtonSize + 10;

struct Layout {
    int firstButtonY;
    IntRectangle list;
    IntRectangle button(int index) const {
        return {(Width - ButtonSize) / 2, firstButtonY + ButtonStep * index, ButtonSize, ButtonSize};
    }
};

inline Layout calculate(int width, int height, int headerHeight, int buttons) {
    const int listGap = 10;
    const int top = headerHeight + 3;
    const int column = ButtonSize * buttons + 2 * (buttons - 1);
    const int listX = Width + listGap;
    return {top + (height - top - column) / 2, {listX, top, width - listX, height - top}};
}

} // namespace SidebarLayout
