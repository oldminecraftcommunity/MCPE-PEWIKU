#include "TextBox.h"
#include "../FontGlyphs.h"
#include "../Screen.h"
#include "../style/Frames.h"
#include "../style/GuiColors.h"
#include "../style/Icons.h"
#include "../../Minecraft.h"
#include "../../../AppPlatform.h"
#include "../../../locale/I18n.h"
#include "../../../platform/input/Keyboard.h"
#include "../../../platform/time.h"
#include "../../../util/StringUtils.h"

constexpr int Padding = 6; // with the frame
constexpr int PadlockColor = 0xff524a49;

const char* const TextBox::extendedASCII =
    "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz1234567890?^~'-_.,;<>!\"#&()=` []{}";

TextBox::TextBox(const std::string& text, int maxLength) : GuiControl(100, 20), text(text), maxLength(maxLength) {}

void TextBox::setFocus(Minecraft* minecraft) {
    if (focused || !canFocus()) return;
    focused = true;
    fullScreen = minecraft->platform()->supportsTouchscreen();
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

void TextBox::render(Minecraft* minecraft, int xm, int ym) {
    const ControlState state = getControlState(canFocus(), held && pointInside(xm, ym), selected && !focused);
    const bool isPressed = state == ControlState::Pressed;
    drawShaded(isPressed ? 0.8f : 1.0f, state == ControlState::Hovered, [&] {
        Frames::draw(minecraft, readOnly ? Frames::LockedField : Frames::Field, getArea());
    });

    const int textY = y + (height - 8) / 2;
    int space = width - 2 * Padding;
    if (readOnly) {
        const int iconX = x + width - Padding - Icons::Padlock.rect.w;
        Icons::draw(minecraft, Icons::Padlock, (float)iconX, (float)textY, PadlockColor);
        space -= Icons::Padlock.rect.w + 3;
    }

    Font* font = minecraft->font;
    const bool showsHint = text.empty() && !focused;
    std::string line = showsHint ? hint : text;
    if (focused) {
        space -= font->width("_");
        if (getTimeMs() / 500 % 2 == 0) line += '_';
    }
    // The end of a long line stays visible
    size_t start = 0;
    while (start < line.size() && font->width(line.substr(start)) > space)
        FontGlyphs::next(line, start);
    font->draw(
        line.substr(start), (float)(x + Padding), (float)textY, showsHint ? GuiColors::Placeholder : GuiColors::White
    );
}

void TextBox::renderFullScreen(Minecraft* minecraft, int xm, int ym) {
    const Screen* screen = minecraft->screen;
    done.msg = I18n::get("gui.done");
    done.x = screen->width - done.width;

    fill(0, 0, screen->width, screen->height, 0xff000000);
    minecraft->font->draw(name, 5, 5, 0xffcccccc);
    fill(5, 20, done.x - 5, 37, 0xffffffff);
    fill(6, 21, done.x - 6, 36, 0xff000000);
    minecraft->font->draw(getTimeMs() / 1000 % 2 ? text + '_' : text, 10, 25, 0xffffffff);
    done.render(minecraft, xm, ym);
}

void TextBox::pressFullScreen(int xm, int ym) {
    done.held = done.pointInside(xm, ym);
}

void TextBox::releaseFullScreen(Minecraft* minecraft, int xm, int ym) {
    const bool isClick = done.held && done.pointInside(xm, ym);
    done.held = false;
    if (isClick) minecraft->screen->blurTextBox();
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
