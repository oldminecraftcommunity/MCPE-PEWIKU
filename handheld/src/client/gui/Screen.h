#ifndef NET_MINECRAFT_CLIENT_GUI__Screen_H__
#define NET_MINECRAFT_CLIENT_GUI__Screen_H__

//package net.minecraft.client.gui;

#include <vector>
#include "GuiComponent.h"

class Font;
class Minecraft;
class Button;
class TextBox;
struct IntRectangle;

class Screen: public GuiComponent
{
public:
	Screen();

    virtual void render(int xm, int ym, float a);

    void init(Minecraft* minecraft, int width, int height);
	virtual void init();

    virtual void setSize(int width, int height);
	virtual void setupPositions() {};

	virtual void updateEvents();
    virtual void mouseEvent();
    virtual void keyboardEvent();
	virtual void keyboardTextEvent();
	virtual bool handleBackEvent(bool isDown);

	// The focused text box gets the keyboard
	void focusTextBox(TextBox* box);
	// Ends the text input; false when there was none
	bool blurTextBox();
	void renderTextInput(int xm, int ym);

    virtual void tick() {}

    virtual void removed() {}

    virtual void renderBackground();
    virtual void renderBackground(int vo);
    virtual void renderDirtBackground(int vo);
    virtual void renderMenuBackground();
	// query
	virtual bool renderGameBehind();
	virtual bool hasClippingArea(IntRectangle& out);

    virtual bool isPauseScreen();
	virtual bool isErrorScreen();
	virtual bool isInGameScreen();
    virtual bool closeOnPlayerHurt();

    virtual void confirmResult(bool result, int id) {}
	virtual void lostFocus();
	virtual void toGUICoordinate(int& x, int& y);
protected:
	void updateTabButtonSelection();

	virtual void buttonClicked(Button* button) {}
	virtual void mouseClicked(int x, int y, int buttonNum);
	virtual void mouseReleased(int x, int y, int buttonNum);
	virtual void mouseScrolled(int x, int y, int scrollDelta) {}
	// The button that the pointer highlights at this point
	virtual Button* hoveredButtonAt(int x, int y);
	// The text input of the box has ended
	virtual void textBoxUpdated(TextBox* box) {}

	virtual void keyPressed(int eventKey);
	virtual void keyboardNewChar(char inputChar) {}
public:
	int width;
	int height;
	bool passEvents;
	//GuiParticles* particles;
protected:
	Minecraft* minecraft;
	std::vector<Button*> buttons;
	std::vector<TextBox*> textBoxes; // focused by clicks

	std::vector<Button*> tabButtons; // the arrow keys walk over them
	int tabButtonIndex;

	Font* font;
private:
	void selectOnly(Button* button);
	void hover(Button* button);
	Button* buttonAt(int x, int y);
	Button* releasePressedButton(int x, int y);
	TextBox* releaseTextBox();
	TextBox* textBoxAt(int x, int y);
	Button* clickedButton;
	TextBox* clickedTextBox;
	TextBox* focusedTextBox;
	int pointerX, pointerY; // in window pixels
	bool isSelectedByPointer;
};

#endif /*NET_MINECRAFT_CLIENT_GUI__Screen_H__*/
