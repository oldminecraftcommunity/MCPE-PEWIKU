#pragma once

#include "GuiComponent.h"
#include <vector>

class Button;
class Font;
class GuiControl;
class Minecraft;
class ScrollList;
class TextBox;
struct IntRectangle;

class Screen: public GuiComponent
{
public:
	Screen();

	// Draws the list, then the buttons
	virtual void render(int xm, int ym, float a);

	void init(Minecraft* minecraft, int width, int height);
	virtual void init() {}

	void setSize(int width, int height);
	virtual void setupPositions() {}

	virtual void updateEvents();
	virtual bool handleBackEvent(bool isDown) { return false; }

	// The focused text box gets the keyboard
	void focusTextBox(TextBox* box);
	// Ends the text input; false when there was none
	bool blurTextBox();
	void renderTextInput(int xm, int ym);

	virtual void tick();
	virtual void removed() {}

	virtual bool renderGameBehind() { return true; }
	virtual bool hasClippingArea(IntRectangle& out) { return false; }

	virtual bool isPauseScreen() { return true; }
	virtual bool isErrorScreen() { return false; }
	virtual bool isInGameScreen() { return true; }
	virtual bool closeOnPlayerHurt() { return false; }

	virtual void lostFocus();

	int width, height;
	bool passEvents;

protected:
	virtual void mouseClicked(int x, int y, int buttonNum);
	virtual void mouseReleased(int x, int y, int buttonNum);
	virtual void mouseScrolled(int x, int y, int scrollDelta);
	virtual void keyPressed(int eventKey);
	virtual void keyboardNewChar(char inputChar) {}

	// The game under a shade, or the dirt when there is no game
	void renderBackground();
	void renderMenuBackground();

	// Highlights the control that the arrow keys start from
	void selectFirstControl();
	// Call before the controls of the screen are deleted
	void forgetControls();
	bool isReachedByKeys() const { return selected && !isSelectedByPointer; }
	bool hasPress() const { return pressed != nullptr; }

	Minecraft* minecraft;
	Font* font;

	// The controls that answer to the pointer: the last of the buttons is on top, the list is under them
	std::vector<Button*> buttons;
	ScrollList* list;

	std::vector<GuiControl*> tabOrder; // the arrow keys walk over these controls
	int tabIndex;

private:
	void mouseEvent();
	void keyboardEvent();
	void keyboardTextEvent();

	GuiControl* controlAt(int x, int y);
	GuiControl* releaseControl();
	void select(GuiControl* control);
	void hover(GuiControl* control);
	void walk(int step);

	GuiControl* pressed;
	GuiControl* selected;
	bool isSelectedByPointer;
	TextBox* focusedTextBox;
	int pointerX, pointerY; // in window pixels
};
