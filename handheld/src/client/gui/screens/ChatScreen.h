#ifndef NET_MINECRAFT_CLIENT_GUI_SCREENS__ChatScreen_H__
#define NET_MINECRAFT_CLIENT_GUI_SCREENS__ChatScreen_H__

#include "../Screen.h"
#include "../components/ChatInput.h"
#include "../components/ChatMessageList.h"
#include "../components/ImageWithBackground.h"
#include "../components/touch/HeaderButton.h"

class Chat;

// The messages of the world and the line where the player types
class ChatScreen: public Screen
{
	typedef Screen super;
public:
	ChatScreen();

	void init() override;
	void setupPositions() override;
	void removed() override;

	void updateEvents() override;
	bool handleBackEvent(bool isDown) override;
	void tick() override;
	void render(int xm, int ym, float a) override;

	bool isPauseScreen() override { return false; }
	bool closeOnPlayerHurt() override { return true; }

protected:
	void buttonClicked(Button* button) override;
	void mouseScrolled(int x, int y, int scrollDelta) override;
	void keyPressed(int key) override;
	void keyboardNewChar(char c) override;

private:
	Chat& chat();
	void sendMessage();
	// Closes the screen and forgets the text
	void cancel();
	// The system keyboard covers the lower half of a phone's screen
	void setKeyboardOpen(bool open);
	void inputChanged();
	void layoutInput();
	void showMessages();

	Touch::HeaderButton back, hide;
	ImageWithBackground action; // opens the system keyboard or sends the text
	BlankButton inputArea;
	ChatInput input;
	ChatMessageList messages;

	bool hasSystemKeyboard = false;
	bool isSendRequested = false;
	int shownRevision = 0;
};

#endif /*NET_MINECRAFT_CLIENT_GUI_SCREENS__ChatScreen_H__*/
