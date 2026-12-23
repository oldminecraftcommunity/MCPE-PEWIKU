#include "ButtonSkin.h"
#include "Frames.h"
#include "GuiColors.h"

static const FrameSprite& getFrame(ButtonColor color, bool down) {
    switch (color) {
    case ButtonColor::Green: return down ? Frames::GreenSunken : Frames::GreenRaised;
    case ButtonColor::Red: return down ? Frames::RedSunken : Frames::RedRaised;
    default: return down ? Frames::Sunken : Frames::Raised;
    }
}

void ButtonSkin::draw(Minecraft* minecraft, const IntRectangle& area, ControlState state, ButtonColor color) {
    const bool isDisabled = state == ControlState::Disabled;
    const FrameSprite& frame = getFrame(isDisabled ? ButtonColor::Grey : color, isDown(state));
    drawShaded(isDisabled ? 0.62f : 1.0f, state == ControlState::Hovered, [&] {
        Frames::draw(minecraft, frame, area);
    });
}

int ButtonSkin::getTextColor(ControlState state, ButtonColor color) {
    switch (state) {
    case ControlState::Disabled: return GuiColors::DisabledText;
    case ControlState::Hovered: return GuiColors::HoveredText;
    case ControlState::Pressed: return GuiColors::PressedText;
    case ControlState::Chosen: return GuiColors::White;
    default: return color == ButtonColor::Grey ? GuiColors::Text : GuiColors::White;
    }
}
