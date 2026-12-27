#pragma once

#include "../GuiComponent.h"
#include "../IntRectangle.h"
#include "../../player/input/touchscreen/TouchControls.h"

struct Icon;

// Draws the touch controls over the world. A key is one picture with its sign, already as transparent as it has to be;
// the pause and the chat are ordinary buttons through which the world is seen.
class TouchKeys : public GuiComponent
{
public:
    void render(Minecraft* minecraft, const TouchControls& controls, bool hasUnreadMessages);

private:
    void drawKey(Minecraft* minecraft, const IntRectangle& place, TouchButton button, TouchControls::Look look);
    void drawCornerButton(Minecraft* minecraft, const IntRectangle& place, const Icon& icon, TouchControls::Look look);
    void drawUnreadMark(const IntRectangle& chat);
    void drawStick(const TouchControls& controls);
    // With a soft edge, in window pixels
    void drawDisc(float x, float y, float radius, int color, float hole = 0);
};
