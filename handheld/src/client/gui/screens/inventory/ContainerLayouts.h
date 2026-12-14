#pragma once

#include "GridLayout.h"

constexpr int ContainerMargin = 4; // between the parts of the screen, with the frames

namespace ChestScreenLayout {

// The cells of one side. The sides are halves of the screen.
inline IntRectangle placeCells(int sideX, int sideWidth, int height, int headerHeight) {
	const int border = Frames::Border;
	const int width = GridLayout::fitCells(sideWidth - 2 * ContainerMargin);
	const int top = headerHeight + ContainerMargin + border;
	return { sideX + (sideWidth - width) / 2, top, width, height - top - border - ContainerMargin };
}

}

namespace FurnaceScreenLayout {

constexpr int SlotSize = 32;
constexpr int ArrowSpace = 40; // between the slots on the left and the result

struct Layout {
	IntRectangle cells;
	IntRectangle ingredient, fuel, result;
	int inputLabelY, fuelLabelY, resultLabelY;
	IntRectangle description; // of the result
};

inline Layout calculate(int width, int height, int headerHeight) {
	const int labelHeight = 8, labelGap = 3, flameSpace = 20, sideMargin = 8;
	const int blockHeight = 2 * (labelHeight + labelGap + SlotSize) + flameSpace;

	Layout layout;
	const int border = Frames::Border, top = headerHeight + ContainerMargin + border;
	layout.cells = { sideMargin + border, top, GridLayout::fitCells(width / 2 - 2 * (sideMargin + border)), height - top - border - ContainerMargin };

	const int left = layout.cells.right() + border;
	const int space = (width - left - 2 * SlotSize - ArrowSpace) / 2;
	layout.inputLabelY = headerHeight + (height - headerHeight - blockHeight) / 2;
	layout.ingredient = { left + space, layout.inputLabelY + labelHeight + labelGap, SlotSize, SlotSize };
	layout.fuel = { layout.ingredient.x, layout.ingredient.bottom() + flameSpace, SlotSize, SlotSize };
	layout.fuelLabelY = layout.fuel.bottom() + labelGap;
	layout.result = { layout.ingredient.right() + ArrowSpace, (layout.ingredient.y + layout.fuel.y) / 2, SlotSize, SlotSize };
	layout.resultLabelY = layout.result.y - labelGap - labelHeight;

	const int middle = layout.result.x + SlotSize / 2;
	const int toEdge = width - ContainerMargin - middle, toFuel = middle - layout.fuel.right() - ContainerMargin;
	const int half = toEdge < toFuel ? toEdge : toFuel;
	const int descriptionY = layout.result.bottom() + 6;
	layout.description = { middle - half, descriptionY, 2 * half, height - ContainerMargin - descriptionY };
	return layout;
}

}
