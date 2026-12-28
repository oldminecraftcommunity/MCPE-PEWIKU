#pragma once

#include "ChatLayout.h"
#include "../../GuiComponent.h"
#include "../../../../network/ChatText.h"
#include <deque>
#include <string>
#include <vector>

struct ChatMessage;

// The messages broken into lines: the name with its sign stands once before the messages in a row of one speaker. The
// game and the open chat break them alike. In the game each line lies on a dark strip and fades with its message.
class ChatLines : public GuiComponent
{
public:
    explicit ChatLines(bool isInGame);

    /// @param textWidth ChatLayout::textWidth()
    /// @param first The older messages are left out
    void set(Font& font, const std::deque<ChatMessage>& messages, int textWidth, size_t first = 0);
    /// In the game after each tick: only what fits into the height. The oldest message has its name, also in the middle
    /// of a group
    void setNewest(Font& font, const std::deque<ChatMessage>& messages, int textWidth, int space);

    int getHeight() const;
    // How many of the newest lines fit into the height
    ChatLayout::Fitting fitNewest(int space) const { return ChatLayout::fitNewest(starts, space, steps); }

    // Draws the lines from this one on, but not those outside of the area
    void render(Minecraft* minecraft, int first, int y, const IntRectangle& area);

private:
    enum class Sign { None, Face, Server, Action, Event };
    // A piece of a line with one color
    struct Part {
        std::string text;
        int x, color;
    };
    struct Line {
        Sign sign; // only in the first line of a group, like the name
        std::vector<Part> parts;
        int right;
        float opacity;
    };

    static Sign getSign(ChatSpeaker speaker);
    void add(Font& font, const ChatMessage& message, bool isFirstOfGroup, int textWidth, float opacity);
    // A part of the message's text, the nick in it has its own color
    static void addText(Font& font, const ChatMessage& message, size_t start, size_t length, Line& line);
    void renderLine(Minecraft* minecraft, const Line& line, int y);

    const bool isInGame;
    const ChatLayout::Steps steps;
    std::vector<Line> lines;
    std::vector<bool> starts; // whether a line begins a group
};
