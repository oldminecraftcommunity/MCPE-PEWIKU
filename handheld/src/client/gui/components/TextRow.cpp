#include "TextRow.h"
#include "../Font.h"

constexpr int Margin = 3; // above and under the text

TextRow::TextRow(Font& font, const std::string& text, int color) : font(font), text(text), color(color) {}

void TextRow::setupPositions() {
    lines = font.wrapWords(text, (float)width);
    height = (int)lines.size() * font.lineHeight + 2 * Margin;
}

void TextRow::render(Minecraft*, int, int) {
    int top = y + Margin;
    for (const std::string& line : lines) {
        drawString(&font, line, x, top, color);
        top += font.lineHeight;
    }
}
