#pragma once

#include "ImageButton.h"
#include "PackedScrollContainer.h"
#include <deque>

class Font;
struct ChatMessage;

// The messages on the chat screen. The newest one is at the bottom of the area.
class ChatMessageList : public PackedScrollContainer {
public:
	// Stays at the newest message unless the player has scrolled up
	void show(Font* font, const std::deque<ChatMessage>& messages, const IntRectangle& area);

private:
	int getHiddenHeightBelow() const;
};
