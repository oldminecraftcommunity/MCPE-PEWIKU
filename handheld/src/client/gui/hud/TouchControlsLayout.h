#pragma once

#include <array>
#include <cstddef>

#include "../GuiScale.h"
#include "../IntRectangle.h"
#include "StickMotion.h"

enum class WalkControl { Cross, Stick };

enum class TouchButton {
    Up,
    Left,
    Right,
    Down,
    // They appear while the player walks forward
    UpLeft,
    UpRight,
    Jump,
    Sneak,
    // In flight, instead of the two above
    Rise,
    Fall,
    StopFlying,
    Pause,
    Chat,
};

// Where the touch controls stand over the world, in window pixels
class TouchControlsLayout
{
public:
    static constexpr int Buttons = 13;
    // In points of a picture. The buttons for walking have their own scale: the frame grows with them and stays sharp
    static constexpr int ButtonSize = 24, Gap = 2, CornerButtonSize = 20;
    // To the edges of the window, in points of the interface
    static constexpr int Edge = 8, CornerEdge = 4;

    struct Style {
        WalkControl walk = WalkControl::Cross;
        // -1, 0 or 1: a step smaller than the interface, the same, a step larger
        int size = 0;
        bool isLeftHanded = false;
        // The jump and sneaking change places. Usually the jump is at the side and sneaking in the middle of the cross,
        // or below the jump next to a stick
        bool isJumpSwapped = false;
    };

    /// @param step GuiScale::getStep() of the scale that suits the window
    TouchControlsLayout(int width, int height, GuiScale scale, int step, const Style& style);

    const Style& getStyle() const { return style; }
    /// Window pixels for one point of the picture
    int getUnit(TouchButton button) const;

    /// Without a size when a stick replaces the button
    const IntRectangle& get(TouchButton button) const { return buttons[static_cast<std::size_t>(button)]; }
    /// The cross or the circle of the stick
    const IntRectangle& getWalkArea() const { return walkArea; }
    /// The width of the knob of the stick
    int getKnobSize() const;
    /// How far the knob goes from the middle. A point stays between it and the circle
    int getKnobTravel() const;
    /// How far a finger pulls the knob, in shares of its travel. It may be far away from the circle
    StickMotion::Point getPull(int x, int y) const;
    /// In the same shares: half of the knob is outside the circle
    float getFarthestPull() const;

    /// How many slots of the hotbar fit next to the controls
    int countSlots(float pixelsPerMillimeter) const;

private:
    void place(TouchButton button, int x, int y, int size);
    float getWalkEdgeAtHotbar() const;

    int width;
    GuiScale scale;
    Style style;
    int unit, smallUnit;
    IntRectangle walkArea;
    std::array<IntRectangle, Buttons> buttons;
};
