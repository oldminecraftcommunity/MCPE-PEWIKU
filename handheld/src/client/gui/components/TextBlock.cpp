#include "TextBlock.h"
#include "../Font.h"
#include "../../Minecraft.h"

void TextBlock::add(const std::string& text, int color) {
    if (!text.empty()) paragraphs.push_back({text, color, {}});
}

void TextBlock::wrap(Font& font) {
    lineHeight = font.lineHeight;
    height = 0;
    for (Paragraph& paragraph : paragraphs) {
        paragraph.lines = font.wrapWords(paragraph.text, (float)width);
        if (height > 0) height += ParagraphGap;
        height += (int)paragraph.lines.size() * lineHeight;
    }
}

void TextBlock::render(Minecraft* minecraft, int, int) {
    int top = y;
    for (const Paragraph& paragraph : paragraphs) {
        for (const std::string& line : paragraph.lines) {
            drawCenteredString(minecraft->font, line, x + width / 2, top, paragraph.color);
            top += lineHeight;
        }
        top += ParagraphGap;
    }
}
