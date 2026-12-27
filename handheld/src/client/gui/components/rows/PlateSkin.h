#pragma once

#include "../../IntRectangle.h"
#include "../../style/ControlState.h"

class Minecraft;

// The ground of a row that opens something. It has the tone of the page and only its edges stand out.
namespace PlateSkin {
void draw(Minecraft* minecraft, const IntRectangle& area, ControlState state = ControlState::Normal);
} // namespace PlateSkin
