#include "PlateSkin.h"
#include "../../style/Frames.h"

void PlateSkin::draw(Minecraft* minecraft, const IntRectangle& area, ControlState state) {
    drawInState(state, [&] { Frames::draw(minecraft, NewFrames::Row, area); });
}
