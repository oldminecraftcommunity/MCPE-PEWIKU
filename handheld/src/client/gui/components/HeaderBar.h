#pragma once

#include "buttons/Button.h"

// "Header" in Touchscreen mode
class HeaderBar : public Button {
	typedef Button super;
public:
	HeaderBar(int id, const std::string& msg);
	HeaderBar(int id, int x, int y, const std::string& msg);
	HeaderBar(int id, int x, int y, int w, int h, const std::string& msg);
protected:
	virtual void renderBg(Minecraft* minecraft, int xm, int ym);
	virtual void render(Minecraft* minecraft, int xm, int ym);
public:
	int xText;
};
