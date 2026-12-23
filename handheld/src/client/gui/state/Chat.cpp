#include "Chat.h"

void Chat::add(const std::string& text) {
    messages.push_back({text, 0});
    if (messages.size() > MAX_MESSAGES) messages.pop_front();
    ++revision;
    if (hidden && !open) unread = true;
}

void Chat::tick() {
    for (ChatMessage& message : messages)
        ++message.ticks;
}

void Chat::clear() {
    messages.clear();
    ++revision;
    unread = false;
    draft.clear();
}

void Chat::setOpen(bool open) {
    this->open = open;
    if (open) unread = false;
    sent.rewind();
}
