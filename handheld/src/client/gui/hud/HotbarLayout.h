#pragma once

#include "../GuiScale.h"
#include "../IntRectangle.h"

namespace HotbarLayout {

constexpr int SlotStep = 20, Height = 22;

// Anchor to window pixels. The last row of the interface may be only partly visible.
inline IntRectangle place(int width, int height, GuiScale scale, int slots) {
	const int left = scale.lengthOf(width) / 2 - SlotStep / 2 * slots;
	return { left * scale.value, height - Height * scale.value, (SlotStep * slots + 2) * scale.value, Height * scale.value };
}

inline int slotAt(const IntRectangle& bar, GuiScale scale, int x, int y) {
	const int column = x - bar.x - scale.value;
	if (!bar.contains(x, y) || column < 0 || column >= bar.w - 2 * scale.value) return -1;
	return column / (SlotStep * scale.value);
}

}
