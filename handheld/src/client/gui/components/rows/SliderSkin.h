#pragma once

#include "../../IntRectangle.h"
#include "../../style/ControlState.h"

class Minecraft;

// The parts that a slider and a switch have in common
namespace SliderSkin {
void drawTrack(Minecraft* minecraft, int left, int right, int middle, bool isLit);
void drawMark(Minecraft* minecraft, int x, int middle, bool isLit);
void drawKnob(Minecraft* minecraft, const IntRectangle& area, bool isOn, ControlState state);
} // namespace SliderSkin
