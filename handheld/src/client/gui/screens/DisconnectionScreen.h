#ifndef NET_MINECRAFT_CLIENT_GUI_SCREENS__DisconnectionScreen_H__
#define NET_MINECRAFT_CLIENT_GUI_SCREENS__DisconnectionScreen_H__

#include "../Screen.h"
#include "../Font.h"
#include "../components/buttons/TextButton.h"
#include "../../Minecraft.h"
#include "../../../locale/I18n.h"
#include <string>

class DisconnectionScreen: public Screen
{
	typedef Screen super;
public:
	DisconnectionScreen(const std::string& msg)
	:	_msg(msg),
		_back(NULL)
	{}

	~DisconnectionScreen() {
		delete _back;
	}

	void init() {
		_back = new TextButton(1, I18n::get("gui.ok"));

		buttons.push_back(_back);
		tabButtons.push_back(_back);

		_back->width = 128;
		_back->x = (width - _back->width) / 2;
		_back->y = height / 2;
	}

	void render( int xm, int ym, float a ) {
		renderBackground();
		super::render(xm, ym, a);

		int y = height / 2 - 32;
		for (const std::string& line : font->wrapWords(_msg, width * 0.9f)) {
			drawCenteredString(font, line, width / 2, y, 0xffffffff);
			y += font->lineHeight;
		}
	}

	void buttonClicked(Button* button) {
		if (button->id == _back->id) {
			minecraft->leaveGame();
		}
	}
	bool isInGameScreen() { return false; }

private:
	std::string _msg;
	Button* _back;
};

#endif /*NET_MINECRAFT_CLIENT_GUI_SCREENS__DisconnectionScreen_H__*/
