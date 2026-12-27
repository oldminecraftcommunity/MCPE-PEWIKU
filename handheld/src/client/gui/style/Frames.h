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
constexpr int Border = 2; // of the frames in our own sheet

constexpr FrameSprite Raised = {Sheets::Controls, {0, 0, 8, 8}, Border};
constexpr FrameSprite Sunken = {Sheets::Controls, {8, 0, 8, 8}, Border};
constexpr FrameSprite GreenRaised = {Sheets::Controls, {16, 0, 8, 8}, Border};
constexpr FrameSprite GreenSunken = {Sheets::Controls, {24, 0, 8, 8}, Border};
constexpr FrameSprite RedRaised = {Sheets::Controls, {32, 0, 8, 8}, Border};
constexpr FrameSprite RedSunken = {Sheets::Controls, {40, 0, 8, 8}, Border};
constexpr FrameSprite Well = {Sheets::Controls, {48, 0, 8, 8}, Border}; // around a list
constexpr FrameSprite Cell = {Sheets::Controls, {56, 0, 8, 8}, Border};
constexpr FrameSprite Field = {Sheets::Controls, {64, 0, 8, 8}, Border};
constexpr FrameSprite LockedField = {Sheets::Controls, {72, 0, 8, 8}, Border};
constexpr FrameSprite Chosen = {Sheets::Controls, {80, 0, 12, 12}, 4}; // around the one in use

constexpr FrameSprite Background = {Sheets::Sprites, {0, 0, 16, 16}, 4};
constexpr FrameSprite Panel = {Sheets::Sprites, {34, 43, 14, 14}, 3};
constexpr FrameSprite TabOnLeft = {Sheets::Sprites, {49, 43, 14, 14}, 3};
constexpr FrameSprite TabOnRight = {Sheets::Sprites, {65, 55, 14, 14}, 3};

enum class Parts { All, WithoutMiddle, WithoutRightSide };

// Takes the GL colour and the blending as they are
void draw(
    Minecraft* minecraft, const FrameSprite& sprite, float x, float y, float width, float height,
    Parts parts = Parts::All
);
void draw(Minecraft* minecraft, const FrameSprite& sprite, const IntRectangle& area, Parts parts = Parts::All);
} // namespace Frames

// Of the new interface
namespace NewFrames {
constexpr FrameSprite frame(int column, int row) {
    return {NewSheets::Controls, {16 * column, 16 * row, 8, 8}, Frames::Border};
}
constexpr FrameSprite panel(int column) {
    return {NewSheets::Controls, {16 * column, 32, 14, 14}, 3};
}

constexpr FrameSprite Button = frame(0, 0), ButtonDown = frame(1, 0);
constexpr FrameSprite Green = frame(2, 0), GreenDown = frame(3, 0);
constexpr FrameSprite Red = frame(4, 0), RedDown = frame(5, 0);
constexpr FrameSprite Row = frame(0, 1), RowChosen = frame(1, 1); // a plate in the tone of the ground, a hollow in it
constexpr FrameSprite Field = frame(2, 1), List = frame(3, 1), Cell = frame(4, 1), Slot = frame(5, 1);
constexpr FrameSprite Panel = panel(0), PanelTab = panel(1), PanelTabRight = panel(3);
constexpr FrameSprite Chosen = {NewSheets::Controls, {32, 32, 12, 12}, 4}; // around the slot in use
} // namespace NewFrames
