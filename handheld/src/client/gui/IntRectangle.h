#pragma once

struct IntRectangle {
	IntRectangle() : x(0), y(0), w(1), h(1) {}
	IntRectangle(int x, int y, int w, int h) : x(x), y(y), w(w), h(h) {}

	int right() const { return x + w; }
	int bottom() const { return y + h; }
	bool contains(int px, int py) const { return px >= x && py >= y && px < right() && py < bottom(); }
	// The same rectangle with every side moved inwards
	IntRectangle inset(int distance) const { return IntRectangle(x + distance, y + distance, w - 2 * distance, h - 2 * distance); }

	int x, y;
	int w, h;
};
