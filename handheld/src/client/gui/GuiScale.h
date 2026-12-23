#pragma once

#include "../../util/Mth.h"
#include <cmath>

// How many window pixels one pixel of the interface takes. It is always a whole number: textures and text stay sharp.
struct GuiScale {
    struct Window {
        int width, height;
        float pixelsPerMillimeter;
        bool isTouched; // by fingers, which need larger buttons than a mouse
    };

    // All parts of every screen fit an interface of this size
    static constexpr int MinWidth = 240, MinHeight = 154;

    // The size option moves the scale that suits the window: -1 makes the interface smaller, 1 makes it larger
    static GuiScale choose(const Window& window, int sizeOption);

    explicit GuiScale(int value) : value(value) {}

    // The size of the window in pixels of the interface. The edge of the window can cut the last one.
    int lengthOf(int windowLength) const { return (windowLength + value - 1) / value; }
    // Only the pixels of the interface that the window shows whole
    int wholeLengthOf(int windowLength) const { return windowLength / value; }
    // The pixel of the interface at a point of the window; negative to the left of the window and above it
    int pixelAt(int windowPosition) const { return Mth::floor(toGui((float)windowPosition)); }
    float toGui(float windowLength) const { return windowLength / value; }
    // A position of the interface moved up or left to the nearest window pixel
    float align(float position) const { return Mth::floor(position * value + 0.01f) / (float)value; }

    // Window pixels for one pixel of the font: the usual text takes as many as the interface, a number on an item
    // a half of them, and the name next to the pointer two thirds
    int countTextPixels() const { return (value + 1) / 2; }
    int nameTextPixels() const { return (2 * value + 2) / 3; }

    int value;
};

inline GuiScale GuiScale::choose(const Window& window, int sizeOption) {
    const int UsualScale = 4;
    const int TallHeight = 270; // an interface that is higher looks tiny
    const float FingerMillimeters = 7, ButtonHeight = 26;

    const int largest = Mth::Max(1, Mth::Min(window.width / MinWidth, window.height / MinHeight));
    int wanted = Mth::Max(UsualScale, window.height / TallHeight);
    if (window.isTouched)
        wanted = Mth::Max(wanted, (int)std::ceil(FingerMillimeters * window.pixelsPerMillimeter / ButtonHeight));

    const int automatic = Mth::Min(wanted, largest);
    const int step = Mth::Max(1, automatic / 4);
    return GuiScale(Mth::clamp(automatic + sizeOption * step, 1, largest));
}
