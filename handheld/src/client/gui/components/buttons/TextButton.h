#pragma once

#include "Button.h"
#include "../../style/ButtonSkin.h"

class TextButton : public Button {
	typedef Button super;
public:
	TextButton(int id, const std::string& msg);
	TextButton(int id, int x, int y, const std::string& msg);
	TextButton(int id, int x, int y, int w, int h, const std::string& msg);
	bool toggled = false;
	bool outlined = false;
	int textColor = 0; // replaces the usual colour of an active button
protected:
	void renderFace(Minecraft*, int, int) override;
	void renderBg(Minecraft* minecraft, int xm, int ym) override;
private:
	ButtonSkin skin;
};
