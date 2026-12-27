#include "CaptionedRow.h"
#include "../../Font.h"
#include "../../style/Colors.h"

constexpr int CaptionHeight = 11, NoteGap = 4, BelowNote = 5;

CaptionedRow::CaptionedRow(Font& font, const std::string& caption, GuiElement* control, const Spaces& spaces)
    : font(font), caption(caption), control(addChild(control)), spaces(spaces) {}

void CaptionedRow::setupPositions() {
    control.x = x + spaces.inset;
    control.y = y + spaces.above + CaptionHeight;
    control.width = width - 2 * spaces.inset;
    control.setupPositions();

    noteLines = font.wrapWords(note, (float)control.width);
    height = spaces.above + CaptionHeight + control.height;
    height += noteLines.empty() ? spaces.below : NoteGap + (int)noteLines.size() * font.lineHeight + BelowNote;
}

void CaptionedRow::render(Minecraft* minecraft, int xm, int ym) {
    drawString(&font, font.cutToWidth(caption, (float)control.width), control.x, y + spaces.above, Colors::Soft);
    GuiElementContainer::render(minecraft, xm, ym);
    int top = control.y + control.height + NoteGap;
    for (const std::string& line : noteLines) {
        drawString(&font, line, control.x, top, Colors::Dim);
        top += font.lineHeight;
    }
}
