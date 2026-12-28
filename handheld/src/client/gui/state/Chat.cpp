#include "Chat.h"

#include "../../../SharedConstants.h"
#include "../../../util/Mth.h"
#include <utility>

float ChatMessage::getOpacity() const {
    constexpr float Life = 10.0f * SharedConstants::TicksPerSecond;
    constexpr float Least = 1 / 255.0f;
    const float left = Mth::clamp((1 - ticks / Life) * 10, 0.0f, 1.0f);
    return left * left < Least ? 0 : left * left;
}

void Chat::add(ChatLine line) {
    const bool isAwaited = line.speaker != ChatSpeaker::Game && !awaited.empty() && line.text == awaited;
    if (isAwaited) awaited.clear();
    const bool isOwn = isAwaited || line.isOwn;
    messages.push_back({std::move(line)});
    if (messages.size() > MAX_MESSAGES) messages.pop_front();
    ++revision;
    if (hidden && !open && !isOwn) unread = true;
    if (!atEnd) ++newMessages;
}

void Chat::addSent(const std::string& text) {
    sent.add(text);
    awaited = text;
}

void Chat::tick() {
    for (ChatMessage& message : messages)
        ++message.ticks;
}

void Chat::clear() {
    messages.clear();
    ++revision;
    unread = false;
    awaited.clear();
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
