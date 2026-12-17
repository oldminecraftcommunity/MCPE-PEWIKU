#pragma once

#include "../GuiScale.h"
#include "../IntRectangle.h"

namespace HotbarLayout {

constexpr int SlotStep = 20, Height = 22;

// Anchor to window pixels. The last row of the interface may be only partly visible.
inline IntRectangle place(int width, int height, GuiScale scale, int slots) {
	const int barWidth = (SlotStep * slots + 2) * scale.value;
	const int barHeight = Height * scale.value;
	return { (width - barWidth) / 2, height - barHeight, barWidth, barHeight };
}

inline int slotAt(const IntRectangle& bar, GuiScale scale, int x, int y) {
	const int column = x - bar.x - scale.value;
	if (!bar.contains(x, y) || column < 0 || column >= bar.w - 2 * scale.value) return -1;
	return column / (SlotStep * scale.value);
}

}
