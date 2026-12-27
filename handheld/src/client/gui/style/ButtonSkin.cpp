#include "ButtonSkin.h"
#include "Colors.h"
#include "Frames.h"

static const FrameSprite& getFrame(ButtonColor color, bool down) {
    switch (color) {
    case ButtonColor::Green: return down ? NewFrames::GreenDown : NewFrames::Green;
    case ButtonColor::Red: return down ? NewFrames::RedDown : NewFrames::Red;
    default: return down ? NewFrames::ButtonDown : NewFrames::Button;
    }
}

void ButtonSkin::draw(Minecraft* minecraft, const IntRectangle& area, ControlState state, ButtonColor color) {
    const bool isDisabled = state == ControlState::Disabled;
    const FrameSprite& frame = getFrame(isDisabled ? ButtonColor::Grey : color, isDown(state));
    drawShaded(isDisabled ? 0.66f : 1.0f, state == ControlState::Hovered, [&] {
        Frames::draw(minecraft, frame, area);
    });
}

int ButtonSkin::getTextColor(ControlState state, ButtonColor color) {
    switch (state) {
    case ControlState::Disabled: return Colors::Off;
    case ControlState::Hovered: return Colors::White;
    case ControlState::Pressed: return Colors::Soft;
    case ControlState::Chosen: return Colors::White;
    default: return color == ButtonColor::Grey ? (int)Colors::Text : Colors::White;
    }
}
