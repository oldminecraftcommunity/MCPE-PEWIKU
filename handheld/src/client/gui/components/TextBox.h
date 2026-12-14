#ifndef NET_MINECRAFT_CLIENT_GUI_COMPONENTS__TextBox_H__
#define NET_MINECRAFT_CLIENT_GUI_COMPONENTS__TextBox_H__

#include "GuiElement.h"
#include "buttons/TextButton.h"
#include "../../Options.h"

// One line of UTF-8 text. It is edited in place or, when the system keyboard covers a part of the
// screen, on a black page with the text at the top. Screen::focusTextBox starts the input.
class TextBox : public GuiElement {
public:
	explicit TextBox(const std::string& text = "", int maxLength = 16);
	// Edits a text option and stores it when the focus is lost
	TextBox(Minecraft*, const Options::Option*);

	// All characters are allowed when the list is empty
	void setValidChars(const std::string& chars) { validChars = chars; }
	// The text can be read but not edited: a flat box of the panel colour with a padlock
	void setReadOnly(bool readOnly) { this->readOnly = readOnly; }
	bool canFocus() const { return active && !readOnly; }
	void setFocus(Minecraft*);
	bool loseFocus(Minecraft*);

	void render(Minecraft*, int, int) override;
	void topRender(Minecraft*, int xm, int ym) override;
	bool suppressOtherGUI() override { return focused && fullScreen; }
	void focusuedMouseClicked(Minecraft*, int x, int y, int button) override;
	void focusuedMouseReleased(Minecraft*, int x, int y, int button) override;
	void keyPressed(Minecraft*, int key) override;
	void keyboardNewChar(Minecraft*, std::string value, bool) override;
	void setTextboxText(const std::string&) override;

	static const char* const extendedASCII;

	std::string text;
	std::string name; // shown while the text is empty and above the full-screen input
	bool focused = false;

private:
	void drawPadlock(int x, int y, int color);

	const Options::Option* option = nullptr;
	bool readOnly = false;
	bool fullScreen = false;
	TextButton done;
	bool donePressed = false;
	int maxLength;
	std::string validChars;
	std::string pending; // bytes of an unfinished character
};

#endif /*NET_MINECRAFT_CLIENT_GUI_COMPONENTS__TextBox_H__*/
