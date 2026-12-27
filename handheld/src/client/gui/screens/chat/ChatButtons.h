#pragma once

#include "../../components/buttons/IconButton.h"
#include "../../components/buttons/TextButton.h"

// Hides the messages in the game. The eye is crossed out while they are hidden.
class ChatEyeButton : public IconButton
{
public:
    ChatEyeButton();

    bool isOpen = true;

protected:
    void renderFace(Minecraft* minecraft, ControlState state) override;
};

// While it is chosen, the host writes from the server
class ServerSwitch : public TextButton
{
public:
    ServerSwitch();

protected:
    void renderBackground(Minecraft* minecraft, ControlState state) override;
    void renderFace(Minecraft* minecraft, ControlState state) override;
};

// Leads down to the messages that have come since the player scrolled up. ChatLayout::newButton() places it.
class NewMessagesButton : public TextButton
{
protected:
    void renderFace(Minecraft* minecraft, ControlState state) override;
};
