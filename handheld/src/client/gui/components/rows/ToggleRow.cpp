#include "ToggleRow.h"
#include "SliderSkin.h"
#include "../PageLayout.h"
#include "../../Font.h"
#include "../../style/Colors.h"
#include "../../../Minecraft.h"

constexpr int SwitchWidth = 22, KnobSize = 11, SwitchGap = 4;

ToggleRow::ToggleRow(const std::string& text, bool isOn) : Button(0, DefaultHeight), text(text), isOn(isOn) {}

void ToggleRow::click(Minecraft* minecraft) {
    isOn = !isOn;
    Button::click(minecraft);
}

void ToggleRow::renderFace(Minecraft* minecraft, ControlState state) {
    Font* font = minecraft->font;
    const int left = x + leftInset, switchX = x + width - rightInset - SwitchWidth;
    const int color = state == ControlState::Disabled  ? Colors::Off
                      : state == ControlState::Hovered ? Colors::White
                                                       : Colors::Soft;
    if (state == ControlState::Hovered)
        fill(PageLayout::hoverGround(getArea(), leftInset, rightInset), Colors::RowHover);
    drawString(font, font->cutToWidth(text, (float)(switchX - SwitchGap - left)), left, y + (height - 8) / 2, color);

    const int middle = y + height / 2;
    const int knobX = isOn ? switchX + SwitchWidth - KnobSize : switchX;
    const bool isLit = isOn && state != ControlState::Disabled;
    SliderSkin::drawTrack(minecraft, switchX, switchX + SwitchWidth, middle, isLit);
    SliderSkin::drawKnob(minecraft, {knobX, middle - KnobSize / 2, KnobSize, KnobSize}, isOn, state);
}
