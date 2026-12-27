#include "ToggleRow.h"
#include "../PageLayout.h"
#include "../../Font.h"
#include "../../style/Colors.h"
#include "../../../Minecraft.h"

constexpr int SwitchWidth = 24, KnobSize = 11, TrackHeight = 5, SwitchGap = 6;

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
        fill({x + PageLayout::EdgeWidth, y, width - 2 * PageLayout::EdgeWidth, height}, Colors::RowHover);
    drawString(font, font->cutToWidth(text, (float)(switchX - SwitchGap - left)), left, y + (height - 8) / 2, color);

    const int middle = y + height / 2;
    const int trackY = middle - TrackHeight / 2, knobY = middle - KnobSize / 2;
    const int knobX = isOn ? switchX + SwitchWidth - KnobSize : switchX;
    const bool isLit = isOn && state != ControlState::Disabled;
    fill(
        switchX, trackY, switchX + SwitchWidth, trackY + TrackHeight,
        isLit ? ControlColors::OnTrack : ControlColors::OffTrack
    );
    fill(
        knobX, knobY, knobX + KnobSize, knobY + KnobSize,
        state == ControlState::Disabled ? Colors::Off : tintColor(isOn ? ControlColors::On : ControlColors::Off, state)
    );
}
