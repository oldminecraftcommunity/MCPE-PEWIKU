#pragma once

#include "ChatLayout.h"
#include "ChatLines.h"
#include "../../components/ScrollList.h"
#include <deque>

class Font;
struct ChatMessage;

// The messages on the chat screen. The newest one is at the bottom of the area.
class ChatMessageList : public ScrollList
{
public:
    ChatMessageList();

    // Stays at the newest message unless the player has scrolled up
    void show(Font& font, const std::deque<ChatMessage>& messages, const ChatLayout::Layout& layout);

protected:
    void renderBar(float hiddenAbove, float brightness) override;

private:
    struct Content : GuiElement {
        void render(Minecraft* minecraft, int, int) override { lines.render(minecraft, 0, y, seen); }
        ChatLines lines{false};
        IntRectangle seen; // the area of the list
    };

    Content& content; // the only row
    IntRectangle barTrack;
};
