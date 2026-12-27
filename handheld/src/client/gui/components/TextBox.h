#pragma once

#include "GuiControl.h"
#include "buttons/TextButton.h"
#include <functional>
#include <string>

// One line of UTF-8 text. It is edited in place or, when the system keyboard covers a part of the
// screen, on a black page with the text at the top. Screen::focusTextBox starts the input.
class TextBox : public GuiControl
{
public:
    explicit TextBox(const std::string& text = "", int maxLength = 16);

    // All characters are allowed when the list is empty
    void setValidChars(const std::string& chars) { validChars = chars; }
    // The text can be read but not edited
    void setReadOnly(bool readOnly) { this->readOnly = readOnly; }
    bool canFocus() const { return active && !readOnly; }
    void setFocus(Minecraft* minecraft);
    void loseFocus(Minecraft* minecraft);
    void setText(const std::string& text);

    void render(Minecraft* minecraft, int xm, int ym) override;
    void click(Minecraft* minecraft) override;

    void keyPressed(int key);
    void keyboardNewChar(char c);

    // The input on a page of its own
    virtual bool isFullScreen() const { return focused && fullScreen; }
    void renderFullScreen(Minecraft* minecraft, int xm, int ym);
    void pressFullScreen(int xm, int ym);
    void releaseFullScreen(Minecraft* minecraft, int xm, int ym);

    static const char* const extendedASCII;

    std::string text;
    std::string name; // above the full-screen input
    std::string hint; // shown while the text is empty
    std::function<void()> onInputEnd;
    bool focused = false;

protected:
    bool isReadOnly() const { return readOnly; }

private:
    bool readOnly = false;
    bool fullScreen = false;
    TextButton done;
    int maxLength;
    std::string validChars;
    std::string pending; // bytes of an unfinished character
};
