#pragma once

#include "../../style/Frames.h"

// Cells of a grid with items and the frame around them
namespace GridLayout {

constexpr int CellSize = 26;
constexpr int Margin = 4; // between the frame and the cells

// The width that cells fill without a gap at the sides, next to the margins
constexpr int fitCells(int available, int margin = 0) {
	return (available - 2 * margin) / CellSize * CellSize + 2 * margin;
}

constexpr int fitFramed(int available) {
	return fitCells(available - 2 * Frames::Border, Margin) + 2 * Frames::Border;
}

}
