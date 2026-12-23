#pragma once

#include "MessageScreen.h"

// Says why the game with a server has ended, what to do about it, and leads back to the servers or tries again.
// The connection ends when the screen comes.
class DisconnectionScreen : public MessageScreen
{
public:
    explicit DisconnectionScreen(const std::string& reason);

    void init() override;
    void tick() override;

private:
    const std::string reason;
    bool isClosed = false;
};
