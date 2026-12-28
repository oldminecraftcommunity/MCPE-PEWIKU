#pragma once

#include "../IntRectangle.h"
#include "../../../util/Mth.h"

// The categories next to a list, one under another
namespace CategoryColumnLayout {

constexpr int Step = 31, MinStep = 29;
constexpr int CellSize = 22, CellX = 8;
constexpr int TabX = 4, TabMargin = 3; // above and under the cell
constexpr int TabHeight = CellSize + 2 * TabMargin;
constexpr int EndSpace = TabX; // above the first tab and under the last one

// On a low screen the categories come a bit closer to each other, then they are scrolled
inline int chooseStep(int height, int count) {
    return Mth::clamp((height - 2 * EndSpace) / Mth::Max(1, count), MinStep, Step);
}

// The parts of a category: it is as wide as the column and as high as the step
inline IntRectangle cell(const IntRectangle& category) {
    return {category.x + CellX, category.y + TabMargin, CellSize, CellSize};
}
// The chosen one is open to the list, over the line between them
inline IntRectangle tab(const IntRectangle& category) {
    return {category.x + TabX, category.y, category.w - TabX, TabHeight};
}

} // namespace CategoryColumnLayout
