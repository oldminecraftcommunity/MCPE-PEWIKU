#include "TextRow.h"
#include "../Font.h"

TextRow::TextRow(Font& font, const std::string& text, int color) : font(font), text(text), color(color) {}

void TextRow::setupPositions() {
    lines = font.wrapWords(text, (float)(width - 2 * inset));
    height = (int)lines.size() * font.lineHeight + above + below;
}

void TextRow::render(Minecraft*, int, int) {
    int top = y + above;
    for (const std::string& line : lines) {
        drawString(&font, line, x + inset, top, color);
        top += font.lineHeight;
    }
}
