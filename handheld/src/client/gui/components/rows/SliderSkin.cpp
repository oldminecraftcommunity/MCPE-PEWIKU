#include "SliderSkin.h"
#include "../../style/Frames.h"

void SliderSkin::drawTrack(Minecraft* minecraft, int left, int right, int middle, bool isLit) {
    const FrameSprite& frame = isLit ? Frames::TrackOn : Frames::Track;
    const int height = frame.rect.h;
    drawInState(ControlState::Normal, [&] {
        Frames::draw(minecraft, frame, {left, middle - height / 2, right - left, height});
    });
}

void SliderSkin::drawMark(Minecraft* minecraft, int x, int middle, bool isLit) {
    const FrameSprite& frame = isLit ? Frames::MarkOn : Frames::Mark;
    const int width = frame.rect.w, height = frame.rect.h;
    drawInState(ControlState::Normal, [&] { Frames::draw(minecraft, frame, {x, middle - height / 2, width, height}); });
}

void SliderSkin::drawKnob(Minecraft* minecraft, const IntRectangle& area, bool isOn, ControlState state) {
    const bool isDisabled = state == ControlState::Disabled;
    const FrameSprite& frame = isOn && !isDisabled ? Frames::KnobOn : Frames::Knob;
    const float shade = isDisabled ? 0.86f : state == ControlState::Pressed ? 0.8f : 1.0f;
    drawShaded(shade, state == ControlState::Hovered, [&] { Frames::draw(minecraft, frame, area); });
}
