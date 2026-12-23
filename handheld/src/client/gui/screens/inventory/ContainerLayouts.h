#pragma once

#include "GridLayout.h"

constexpr int ContainerMargin = 4; // between the parts of the screen

namespace ChestScreenLayout {

// The frame of one side. The sides are halves of the screen.
inline IntRectangle placeFrame(int sideX, int sideWidth, int height, int headerHeight) {
    const int width = GridLayout::fitWidth(sideWidth - 2 * ContainerMargin);
    const int top = headerHeight + ContainerMargin;
    return {sideX + (sideWidth - width) / 2, top, width, height - top - ContainerMargin};
}

} // namespace ChestScreenLayout

namespace FurnaceScreenLayout {

constexpr int SlotSize = 32;

struct Layout {
    IntRectangle items; // the frame with them
    IntRectangle ingredient, fuel, result;
    int inputLabelY, fuelLabelY, resultLabelY;
    IntRectangle description; // of the result
};

// The label width is of the widest text at the slots on the left. All texts have the same middles as their slots.
inline Layout calculate(int width, int height, int headerHeight, int labelWidth) {
    const int labelHeight = 8, labelGap = 3, flameSpace = 20, sideMargin = 8, textGap = 4;
    const int fewestArrowSpace = 40, mostArrowSpace = 64;
    const int blockHeight = 2 * (labelHeight + labelGap + SlotSize) + flameSpace;

    Layout layout;
    const int top = headerHeight + ContainerMargin;
    layout.items = {sideMargin, top, GridLayout::fitWidth(width / 2 - 2 * sideMargin), height - top - ContainerMargin};

    // The slots stand as far from each other as the description needs, which lies between the label of the fuel
    // and the edge of the screen
    const int left = layout.items.right() + sideMargin, space = width - sideMargin - left;
    const int labelHalf = (labelWidth > SlotSize ? labelWidth : SlotSize) / 2, slotHalf = SlotSize / 2;
    int distance = (space + textGap) / 2; // between the middles of the slots
    if (distance < SlotSize + fewestArrowSpace) distance = SlotSize + fewestArrowSpace;
    if (distance > SlotSize + mostArrowSpace) distance = SlotSize + mostArrowSpace;
    const int toLabel = distance - labelHalf - textGap, toEdge = space - labelHalf - distance;
    const int descriptionHalf = toLabel < toEdge ? toLabel : toEdge;
    const int middle = left + (space - labelHalf - distance - descriptionHalf) / 2 + labelHalf;

    layout.inputLabelY = headerHeight + (height - headerHeight - blockHeight) / 2;
    layout.ingredient = {middle - slotHalf, layout.inputLabelY + labelHeight + labelGap, SlotSize, SlotSize};
    layout.fuel = {layout.ingredient.x, layout.ingredient.bottom() + flameSpace, SlotSize, SlotSize};
    layout.fuelLabelY = layout.fuel.bottom() + labelGap;
    layout.result = {layout.ingredient.x + distance, (layout.ingredient.y + layout.fuel.y) / 2, SlotSize, SlotSize};
    layout.resultLabelY = layout.result.y - labelGap - labelHeight;
    const int descriptionY = layout.result.bottom() + 6;
    layout.description = {
        middle + distance - descriptionHalf, descriptionY, 2 * descriptionHalf, height - ContainerMargin - descriptionY
    };
    return layout;
}

} // namespace FurnaceScreenLayout
