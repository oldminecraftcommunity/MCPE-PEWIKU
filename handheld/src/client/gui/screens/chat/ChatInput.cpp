#include "ChatInput.h"
#include "../../Font.h"
#include "../../../Minecraft.h"
#include "../../../../SharedConstants.h"
#include <algorithm>

constexpr int Padding = 2;
constexpr int MinHeight = 20;

ChatInput::ChatInput() : TextBox("", SharedConstants::MaxChatLength) {}

void ChatInput::layout(Font* font, int width, int bottom) {
    lines = font->wrapWords(focused ? text + '_' : text, float(width - 2 * Padding));
    this->width = width;
    height = (std::max)(MinHeight, (int)lines.size() * font->lineHeight + 2 * Padding);
    x = 0;
    y = bottom - height;
}

void ChatInput::render(Minecraft* mc, int, int) {
    fill(x, y, x + width, y + height, 0xff000000);
    float top = float(y + Padding);
    for (const std::string& line : lines) {
        mc->font->drawShadow(line, float(x + Padding), top, 0xffffffff);
        top += mc->font->lineHeight;
    }
}
