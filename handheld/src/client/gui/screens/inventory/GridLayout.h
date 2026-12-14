#pragma once

#include "../../components/ScrollListLayout.h"
#include "../../style/Frames.h"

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

}
