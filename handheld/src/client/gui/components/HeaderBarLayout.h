#pragma once

namespace HeaderBarLayout {

struct Title {
    int x, width;
};

// The title stands in the middle of the bar. When the buttons need that place, it moves to the middle of the
// free space, and what does not fit there is cut.
inline Title placeTitle(int left, int right, int barLeft, int barWidth, int textWidth) {
    const int middle = barLeft + (barWidth - textWidth) / 2;
    if (middle >= left && middle + textWidth <= right) return {middle, textWidth};
    const int width = textWidth < right - left ? textWidth : right - left > 0 ? right - left : 0;
    return {left + (right - left - width) / 2, width};
}

} // namespace HeaderBarLayout
