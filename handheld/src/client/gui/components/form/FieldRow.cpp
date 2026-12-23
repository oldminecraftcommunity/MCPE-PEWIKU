#include "FieldRow.h"
#include "../../Font.h"
#include "../../style/GuiColors.h"
#include "../../../../util/Mth.h"

constexpr int ControlGap = 2, NoteGap = 4;

FieldRow::FieldRow(Font& font, const std::string& label) : font(font), label(label) {}

void FieldRow::setupPositions() {
    constexpr int LabelHeight = 11;
    height = label.empty() ? 0 : LabelHeight;

    const int count = (int)controls.size();
    int controlsHeight = 0;
    for (int i = 0; i < count; ++i) {
        GuiControl& control = *controls[i];
        const int left = (width + ControlGap) * i / count, right = (width + ControlGap) * (i + 1) / count - ControlGap;
        control.setArea(IntRectangle(x + left, y + height, right - left, control.height));
        controlsHeight = Mth::Max(controlsHeight, control.height);
    }
    height += controlsHeight;

    noteLines = font.wrapWords(note, (float)width);
    if (!noteLines.empty()) height += NoteGap + (int)noteLines.size() * font.lineHeight;
}

void FieldRow::render(Minecraft* minecraft, int xm, int ym) {
    drawString(&font, label, x, y, GuiColors::Label);
    GuiElementContainer::render(minecraft, xm, ym);
    int top = y + height - (int)noteLines.size() * font.lineHeight;
    for (const std::string& line : noteLines) {
        drawString(&font, line, x, top, GuiColors::Hint);
        top += font.lineHeight;
    }
}
