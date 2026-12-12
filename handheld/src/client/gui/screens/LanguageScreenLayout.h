#pragma once

namespace LanguageScreenLayout {
struct Viewport {
	int x, y, width, height;
};

inline Viewport calculate(int width, int height, int backHeight, int longestLabel) {
	const int top = backHeight + 8;
	const int listWidth = longestLabel + 10;
	return {(width - listWidth) / 2, top, listWidth, height - top};
}

inline bool isTap(int pressY, int releaseY) {
	const int distance = releaseY - pressY;
	return distance >= -2 && distance <= 2;
}

inline int adjacent(int selected, int count, bool next) {
	if (!count) return -1;
	if (selected < 0) return next ? 0 : count - 1;
	return (selected + (next ? 1 : count - 1)) % count;
}
}
