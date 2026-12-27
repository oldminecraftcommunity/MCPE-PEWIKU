#include "MarkRow.h"
#include "../../Font.h"
#include "../../style/Frames.h"
#include "../../style/Colors.h"
#include "../../../Minecraft.h"

MarkRow::MarkRow(const std::string& text) : Button(0, Height), text(text) {}

void MarkRow::renderBackground(Minecraft* minecraft, ControlState state) {
    if (state == ControlState::Hovered) fill(getArea(), Colors::RowHover);
    if (!chosen) return;
    glColor4f2(1, 1, 1, 1);
    Frames::draw(minecraft, NewFrames::RowChosen, getArea());
}

void MarkRow::renderFace(Minecraft* minecraft, ControlState state) {
    constexpr int MarkInset = 3, MarkSize = 11, TextX = 19;
    const IntRectangle mark(x + MarkInset, y + (height - MarkSize + 1) / 2, MarkSize, MarkSize);
    outline(mark, chosen ? ControlColors::ChosenBorder : ControlColors::Border);
    if (chosen) fill(mark.inset(3), ControlColors::On);
    const bool isBright = chosen || state == ControlState::Hovered;
    const int color = isBright ? Colors::White : active ? Colors::Soft : Colors::Off;
    Font* font = minecraft->font;
    drawString(font, font->cutToWidth(text, (float)(width - TextX - 1)), x + TextX, y + (height - 8) / 2, color);
}
