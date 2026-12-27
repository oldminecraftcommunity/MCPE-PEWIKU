#include "ChatMessageList.h"
#include "../../Font.h"
#include "../../components/ScrollListLayout.h"
#include "../../../Minecraft.h"
#include "../../state/Chat.h"
#include <algorithm>

namespace {

const int Padding = 2;

class ChatMessageItem : public GuiElement
{
public:
    ChatMessageItem(Font* font, const std::string& text, int width)
        : GuiElement(width), lines(font->wrapWords(text, float(width - 2 * Padding))) {
        height = (int)lines.size() * font->lineHeight;
    }

    void render(Minecraft* mc, int, int) override {
        float top = float(y);
        for (const std::string& line : lines) {
            mc->font->drawShadow(line, float(x + Padding), top, 0xffffffff);
            top += mc->font->lineHeight;
        }
    }

private:
    std::vector<std::string> lines;
};

} // namespace

void ChatMessageList::show(Font* font, const std::deque<ChatMessage>& messages, const IntRectangle& area) {
    const bool isAtEnd = getHiddenHeightBelow() <= 0;
    clearAll();
    int total = 0;
    for (const ChatMessage& message : messages)
        total +=
            addChild(new ChatMessageItem(font, ChatText::format(message), area.w - ScrollListLayout::BarSpace)).height;
    height = (std::min)(total, area.h);
    width = area.w;
    x = area.x;
    y = area.y + area.h - height;
    setupPositions();
    if (isAtEnd) scrollBy(-getHiddenHeightBelow());
}

int ChatMessageList::getHiddenHeightBelow() const {
    if (children.empty()) return 0;
    return children.back()->getArea().bottom() - getArea().bottom();
}
