#pragma once

#include "SentMessages.h"
#include "../../../network/ChatText.h"
#include <deque>
#include <string>

struct ChatMessage : ChatLine {
    int ticks = 0; // since it appeared

    // In the game: solid most of the time, fades at the end, 0 when it is not seen any more
    float getOpacity() const;
};

// The messages of the current world and everything about the chat that outlives its screen
class Chat
{
public:
    static constexpr size_t MAX_MESSAGES = 150;

    void add(ChatLine line);
    /// A message of the game
    void add(const std::string& text) { add({ChatSpeaker::Game, "", text}); }
    /// The player sends this. The host gives it back, maybe after the chat screen is closed
    void addSent(const std::string& text);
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

    // A message of someone else came while the player could not see it
    bool hasUnread() const { return unread; }

    /// Whether the list of the chat screen shows the newest message, it does when the screen opens
    void setAtEnd(bool isAtEnd);
    /// The messages that came since the player scrolled up
    int countNew() const { return newMessages; }

    SentMessages sent;
    std::string draft; // typed but not sent

private:
    std::deque<ChatMessage> messages;
    int revision = 0;
    bool hidden = false;
    bool open = false;
    bool unread = false;
    std::string awaited; // sent and not back yet
    bool atEnd = true;
    int newMessages = 0;
};
