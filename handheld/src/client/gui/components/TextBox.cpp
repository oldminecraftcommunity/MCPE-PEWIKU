#include "TextBox.h"
#include "../FontGlyphs.h"
#include "../Screen.h"
#include "../../Minecraft.h"
#include "../../../AppPlatform.h"
#include "../../../platform/input/Keyboard.h"
#include "../../../util/StringUtils.h"

const char* const TextBox::extendedASCII =
    "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz1234567890?^~'-_.,;<>!\"#&()=` []{}";

TextBox::TextBox(const std::string& text, int maxLength) : GuiControl(100, 20), text(text), maxLength(maxLength) {}

void TextBox::setFocus(Minecraft* minecraft) {
    if (focused || !canFocus()) return;
    focused = true;
    minecraft->platform()->showKeyboard(text);
}

void TextBox::loseFocus(Minecraft* minecraft) {
    if (!focused) return;
    focused = false;
    pending.clear();
    minecraft->platform()->hideKeyboard();
    if (onInputEnd) onInputEnd();
}

void TextBox::click(Minecraft* minecraft) {
    minecraft->screen->focusTextBox(this);
}

void TextBox::keyPressed(int key) {
    if (!focused || key != Keyboard::KEY_BACKSPACE) return;
    pending.clear();
    Util::utf8RemoveLast(text);
}

void TextBox::keyboardNewChar(char c) {
    pending += c;
    size_t pos = 0;
    while (pos < pending.size()) {
        const unsigned char first = pending[pos];
        const size_t bytes = first < 0xc0 ? 1 : first < 0xe0 ? 2 : first < 0xf0 ? 3 : 4;
        if (pending.size() - pos < bytes) break;

        const size_t begin = pos;
        const int code = FontGlyphs::next(pending, pos);
        if (!Util::isTextCharacter(code)) continue;
        const std::string character = pending.substr(begin, pos - begin);
        if (!validChars.empty() && validChars.find(character) == std::string::npos) continue;
        if (Util::utf8Length(text) < maxLength) text += character;
    }
    pending.erase(0, pos);
}

void TextBox::setText(const std::string& value) {
    text.clear();
    pending.clear();
    for (char c : value)
        keyboardNewChar(c);
}
