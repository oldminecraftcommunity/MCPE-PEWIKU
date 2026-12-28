#pragma once

#include "Sheet.h"
#include "../IntRectangle.h"

class Minecraft;

// A part of a sheet that stretches to any size, while its border keeps the thickness
struct FrameSprite {
    Sheet sheet;
    IntRectangle rect;
    int border;
};

namespace Frames {
constexpr int Border = 2; // of most frames

constexpr FrameSprite frame(int column, int row) {
    return {Sheets::Controls, {16 * column, 16 * row, 8, 8}, Border};
}
constexpr FrameSprite panel(int column) {
    return {Sheets::Controls, {16 * column, 32, 14, 14}, 3};
}

constexpr FrameSprite Button = frame(0, 0), ButtonDown = frame(1, 0);
constexpr FrameSprite Green = frame(2, 0), GreenDown = frame(3, 0);
constexpr FrameSprite Red = frame(4, 0), RedDown = frame(5, 0);
constexpr FrameSprite Row = frame(0, 1), RowChosen = frame(1, 1); // a plate in the tone of the ground, a hollow in it
constexpr FrameSprite Field = frame(2, 1), List = frame(3, 1), Cell = frame(4, 1), Slot = frame(5, 1);
constexpr FrameSprite Panel = panel(0), PanelTab = panel(1), PanelTabRight = panel(3);
constexpr FrameSprite Chosen = {Sheets::Controls, {32, 32, 12, 12}, 4}; // around the slot in use
// Of sliders and switches. Only the length of a track and the size of a knob change.
constexpr FrameSprite Knob = frame(0, 3), KnobOn = frame(1, 3);
constexpr FrameSprite Mark = {Sheets::Controls, {32, 48, 5, 7}, Border};
constexpr FrameSprite MarkOn = {Sheets::Controls, {48, 48, 5, 7}, Border};
constexpr FrameSprite Track = {Sheets::Controls, {64, 48, 8, 3}, 1};
constexpr FrameSprite TrackOn = {Sheets::Controls, {80, 48, 8, 3}, 1};

enum class Parts { All, WithoutMiddle, WithoutRightSide };

// Takes the GL colour and the blending as they are
void draw(
    Minecraft* minecraft, const FrameSprite& sprite, float x, float y, float width, float height,
    Parts parts = Parts::All
);
void draw(Minecraft* minecraft, const FrameSprite& sprite, const IntRectangle& area, Parts parts = Parts::All);
} // namespace Frames
