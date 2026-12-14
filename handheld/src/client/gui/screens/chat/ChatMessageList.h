#pragma once

#include "../../components/buttons/ImageButton.h"
#include "../../components/ScrollList.h"
#include <deque>

class Font;
struct ChatMessage;

// The messages on the chat screen. The newest one is at the bottom of the area.
class ChatMessageList : public ScrollList {
public:
	// Stays at the newest message unless the player has scrolled up
	void show(Font* font, const std::deque<ChatMessage>& messages, const IntRectangle& area);

private:
	int getHiddenHeightBelow() const;
};
