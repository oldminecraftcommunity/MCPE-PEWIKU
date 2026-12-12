#pragma once

namespace PackedScrollLayout {
// Signed content translation, before clamping to the scrollable range.
inline int reveal(int top, int height, int childTop, int childHeight) {
	const int margin = 5;
	if (childTop < top + margin)
		return top + margin - childTop;
	const int bottom = top + height - margin;
	if (childTop + childHeight > bottom)
		return bottom - childTop - childHeight;
	return 0;
}
}
