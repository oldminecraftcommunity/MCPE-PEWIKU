#pragma once

struct IntRectangle {
    constexpr IntRectangle() : x(0), y(0), w(1), h(1) {}
    constexpr IntRectangle(int x, int y, int w, int h) : x(x), y(y), w(w), h(h) {}

    constexpr int right() const { return x + w; }
    constexpr int bottom() const { return y + h; }
    constexpr bool contains(int px, int py) const { return px >= x && py >= y && px < right() && py < bottom(); }
    // The same rectangle with every side moved inwards
    constexpr IntRectangle inset(int distance) const {
        return IntRectangle(x + distance, y + distance, w - 2 * distance, h - 2 * distance);
    }

    int x, y;
    int w, h;
};
