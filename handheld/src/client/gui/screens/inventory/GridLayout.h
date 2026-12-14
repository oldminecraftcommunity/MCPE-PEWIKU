#pragma once

#include "../../style/Frames.h"

// A framed list with cells for items
namespace GridLayout {

constexpr int CellSize = 26;
constexpr int Margin = 4; // between the frame and the cells

// The width of a frame that cells fill without a gap
constexpr int fitWidth(int available) {
	return (available - 2 * (Frames::Border + Margin)) / CellSize * CellSize + 2 * (Frames::Border + Margin);
}

// The cells inside a frame. Their dark left and top borders look like the bottom of the list next to them, so with
// equal margins the right one would seem smaller.
constexpr IntRectangle placeCells(const IntRectangle& frame) {
	const IntRectangle area = frame.inset(Frames::Border + Margin);
	return { area.x - 1, area.y - 1, area.w, area.h };
}

}
