#pragma once

namespace ScrollListLayout {

// How far the content has to move to show a row, before it stops at the ends
inline int reveal(int top, int height, int childTop, int childHeight) {
	const int margin = 5;
	if (childTop < top + margin)
		return top + margin - childTop;
	const int bottom = top + height - margin;
	if (childTop + childHeight > bottom)
		return bottom - childTop - childHeight;
	return 0;
}

struct Bar {
	float y, height; // from the top of the area
};

// The bar shows which part of the content the area has. The offset is the height above the area.
inline Bar placeBar(int areaHeight, int contentHeight, float offset) {
	const float margin = 2, minHeight = 12;
	const float track = areaHeight - 2 * margin;
	float height = track * areaHeight / contentHeight;
	if (height < minHeight) height = minHeight;
	float share = offset / (contentHeight - areaHeight);
	share = share < 0 ? 0 : share > 1 ? 1 : share;
	return { margin + (track - height) * share, height };
}

}
