#pragma once

#include "../GuiComponent.h"
#include "../IntRectangle.h"

struct Icon;

// An ordinary button in the corner of the game. The world is seen through it
class CornerButton : public GuiComponent
{
public:
    void render(Minecraft* minecraft, const IntRectangle& place, const Icon& icon, bool isPressed = false);
    /// Over the button of the chat
    void renderUnreadMark(const IntRectangle& chat);
};
