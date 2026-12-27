#pragma once

#include "ChatButtons.h"
#include "ChatLayout.h"
#include "ChatMessageList.h"
#include "../../Screen.h"
#include "../../components/TextField.h"

class Chat;
class WorldSettings;

// The messages of the world and the line where the player types
class ChatScreen : public Screen
{
    using super = Screen;

public:
    /// @param isFromServer The message starts as one of the server, for those who manage the world
    explicit ChatScreen(bool isFromServer = false);

    void init() override;
    void setupPositions() override;
    void removed() override;

    void updateEvents() override;
    bool handleBackEvent(bool isDown) override;
    void tick() override;
    void render(int xm, int ym, float a) override;

    bool closeOnPlayerHurt() override { return true; }

protected:
    void mouseClicked(const MouseAction& event) override;
    void keyPressed(int key) override;
    void keyboardNewChar(char c) override;

private:
    Chat& chat();
    // Null when the player cannot write from the server
    WorldSettings* getManagedWorld();
    void sendMessage();
    // Closes the screen and forgets the text
    void cancel();
    // The system keyboard covers the lower half of a phone's screen
    void setKeyboardOpen(bool open);
    int getBottom() const;
    void inputChanged();
    void showMessages();
    void showNewCount();

    ChatEyeButton eye;
    IconButton close, send;
    ServerSwitch server;
    NewMessagesButton newMessages;
    TextField input;
    Button inputArea; // opens the system keyboard
    ChatMessageList messages;
    ChatLayout::Layout layout;

    bool hasSystemKeyboard = false;
    bool isSendRequested = false;
    int shownRevision = 0;
};
