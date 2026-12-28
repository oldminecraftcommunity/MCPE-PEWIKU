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
    barTrack = layout.barTrack;

    const int shown = (std::min)(content.height, area.h);
    content.seen = {area.x, area.bottom() - shown, area.w, shown};
    setArea(content.seen);
    setupPositions();
    if (wasAtEnd) scrollToEnd();
}

void ChatMessageList::renderBar(float hiddenAbove, float brightness) {
    ScrollDecor().drawBar(barTrack, height, content.height, hiddenAbove, brightness);
}
