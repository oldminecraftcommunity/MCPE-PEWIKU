#pragma once

#include "MessageScreen.h"

// Says why the game has ended
class DisconnectionScreen : public MessageScreen {
public:
	explicit DisconnectionScreen(const std::string& reason);
};
