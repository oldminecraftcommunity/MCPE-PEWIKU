#include "Chat.h"

#include <utility>

void Chat::add(ChatLine line) {
    messages.push_back({std::move(line)});
    if (messages.size() > MAX_MESSAGES) messages.pop_front();
    ++revision;
    if (hidden && !open) unread = true;
    if (!atEnd) ++newMessages;
}

void Chat::tick() {
    for (ChatMessage& message : messages)
        ++message.ticks;
}

void Chat::clear() {
    messages.clear();
    ++revision;
    unread = false;
    setAtEnd(true);
    draft.clear();
}

void Chat::setAtEnd(bool isAtEnd) {
    atEnd = isAtEnd;
    if (atEnd) newMessages = 0;
}

void Chat::setOpen(bool open) {
    this->open = open;
    if (open) unread = false;
    setAtEnd(true);
    sent.rewind();
}
