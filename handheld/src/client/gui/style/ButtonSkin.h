#pragma once

#include "ControlState.h"
#include "../IntRectangle.h"

class Minecraft;

// Green is for the main action of a screen, red for deleting
enum class ButtonColor { Grey, Green, Red };

namespace ButtonSkin {
void draw(Minecraft* minecraft, const IntRectangle& area, ControlState state, ButtonColor color = ButtonColor::Grey);
int getTextColor(ControlState state, ButtonColor color = ButtonColor::Grey);
} // namespace ButtonSkin
