#include "ChatMessageList.h"
#include "../../components/ScrollDecor.h"
#include "../../state/Chat.h"
#include <algorithm>

ChatMessageList::ChatMessageList() : content(addChild(new Content())) {}

void ChatMessageList::show(Font& font, const std::deque<ChatMessage>& messages, const ChatLayout::Layout& layout) {
    const bool wasAtEnd = isAtEnd();
    const IntRectangle& area = layout.messages;
    content.lines.set(font, messages, ChatLayout::textWidth(area.w));
    content.height = content.lines.getHeight();
    barWay = layout.barWay;

    const int shown = (std::min)(content.height, area.h);
    setArea({area.x, area.bottom() - shown, area.w, shown});
    setupPositions();
    if (wasAtEnd) scrollToEnd();
}

void ChatMessageList::renderDecor(float hiddenAbove, float hiddenBelow, float) {
    ScrollDecor decor;
    decor.drawPageEdges(getArea(), hiddenAbove, hiddenBelow);
    decor.drawChatBar(barWay, height, content.height, hiddenAbove);
}
