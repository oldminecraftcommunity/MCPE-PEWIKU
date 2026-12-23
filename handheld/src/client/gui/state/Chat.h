#pragma once

#include "SentMessages.h"
#include <deque>
#include <string>

struct ChatMessage {
    std::string text;
    int ticks; // since it appeared
};

// The messages of the current world and everything about the chat that outlives its screen
class Chat
{
public:
    static constexpr size_t MAX_MESSAGES = 30;

    void add(const std::string& text);
    void tick();
    // The player has left the world
    void clear();

    // The newest one is the last
    const std::deque<ChatMessage>& getMessages() const { return messages; }
    // Another number after each change of the messages
    int getRevision() const { return revision; }

    // Hidden messages are seen only on the chat screen
    bool isHidden() const { return hidden; }
    void setHidden(bool hidden) { this->hidden = hidden; }

    // Whether the chat screen is open
    bool isOpen() const { return open; }
    void setOpen(bool open);

    // A message came while the player could not see it
    bool hasUnread() const { return unread; }

    SentMessages sent;
    std::string draft; // typed but not sent

private:
    std::deque<ChatMessage> messages;
    int revision = 0;
    bool hidden = false;
    bool open = false;
    bool unread = false;
};
