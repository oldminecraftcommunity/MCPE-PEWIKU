#ifndef NET_MINECRAFT_CLIENT_GUI_COMPONENTS__Button_H__
#define NET_MINECRAFT_CLIENT_GUI_COMPONENTS__Button_H__

//package net.minecraft.client.gui;

#include <string>
#include "GuiElement.h"
#include "../../Options.h"

class Font;
class Minecraft;

class Button: public GuiElement
{
public:
	Button(int id, const std::string& msg);
    Button(int id, int x, int y, const std::string& msg);
    Button(int id, int x, int y, int w, int h, const std::string& msg);
	virtual ~Button() {}
    virtual void render(Minecraft* minecraft, int xm, int ym);

	virtual bool clicked(Minecraft* minecraft, int mx, int my);
    virtual void released(int mx, int my);
    virtual void setPressed();

	bool isInside(int xm, int ym);
protected:
	virtual void renderBg(Minecraft* minecraft, int xm, int ym) {}

	virtual void renderFace(Minecraft* minecraft, int xm, int ym);
	bool hovered(Minecraft* minecraft, int xm, int ym);	
	// The text in the middle, a pixel lower while the button is down
	void drawLabel(Minecraft* minecraft, bool down, int color);
public:
	std::string msg;
	int id;

	bool selected;
};

// @note: A bit backwards, but this is a button that
//        only reacts to clicks, but isn't rendered.
class BlankButton: public Button
{
	typedef Button super;
public:
	BlankButton(int id);
	BlankButton(int id, int x, int y, int w, int h);
};


// @port: remove it here later
// temporary includes - remove after gui ports are complete
#ifndef IN_TOUCH_COMPONENT
#include "touch/TButton.h"
#include "touch/THeader.h"
//
using Touch::TButton;
using Touch::THeader;
#endif

#endif /*NET_MINECRAFT_CLIENT_GUI_COMPONENTS__Button_H__*/
