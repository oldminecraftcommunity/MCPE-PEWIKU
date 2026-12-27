#pragma once

#include "GuiControl.h"
#include <functional>
#include <string>

// UTF-8 text that the player types, TextField draws it. Screen::focusTextBox starts the input.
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

    void click(Minecraft* minecraft) override;

    void keyPressed(int key);
    void keyboardNewChar(char c);

    static const char* const extendedASCII;

    std::string text;
    std::string hint; // shown while the text is empty
    std::function<void()> onInputEnd;
    bool focused = false;

protected:
    bool isReadOnly() const { return readOnly; }

private:
    bool readOnly = false;
    int maxLength;
    std::string validChars;
    std::string pending; // bytes of an unfinished character
};
