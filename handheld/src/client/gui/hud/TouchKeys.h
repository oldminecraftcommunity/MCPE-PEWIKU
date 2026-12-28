#pragma once

#include "CornerButton.h"
#include "StickMotion.h"
#include "../IntRectangle.h"
#include "../../player/input/touchscreen/TouchControls.h"

// Draws the touch controls over the world. A key is one picture with its sign, already as transparent as it has to be;
// the pause and the chat are ordinary buttons through which the world is seen.
class TouchKeys
{
public:
    void render(Minecraft* minecraft, const TouchControls& controls, const StickMotion& stick, bool hasUnreadMessages);

private:
    void drawKey(Minecraft* minecraft, const IntRectangle& place, TouchButton button, TouchControls::Look look);
    void drawStick(const TouchControlsLayout& layout, const StickMotion& stick);
    // With a soft edge, in window pixels
    void drawDisc(float x, float y, float radius, int color, float hole = 0);

    CornerButton cornerButton;
};
