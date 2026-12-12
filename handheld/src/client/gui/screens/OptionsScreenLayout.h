#pragma once

namespace OptionsScreenLayout {
constexpr int categorySize = 28;
constexpr int categoryX = 5;
constexpr int sidebarWidth = categorySize + 10;

struct Layout {
	int headerHeight, firstCategoryY;
	int paneX, paneY, paneWidth, paneHeight;
	int categoryY(int index) const { return firstCategoryY + 29 * index; }
};

inline Layout calculate(int width, int height, int backHeight, int categories) {
	const int header = backHeight + 8;
	const int top = header + 3;
	const int paneX = categorySize + 20;
	// The column is centered with two pixels between the buttons, one is drawn
	const int column = categorySize * categories + 2 * (categories - 1);
	return {header, top + (height - top - column) / 2, paneX, top, width - paneX, height - top};
}
}
