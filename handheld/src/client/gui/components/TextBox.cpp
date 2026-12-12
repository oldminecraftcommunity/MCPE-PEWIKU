#include "TextBox.h"
#include "ControlState.h"
#include "../../Minecraft.h"
#include "../FontGlyphs.h"
#include "../Screen.h"
#include "../../../AppPlatform.h"
#include "../../../locale/I18n.h"
#include "../../../platform/input/Keyboard.h"
#include "../../../platform/time.h"
#include "../../../util/StringUtils.h"

const char* const TextBox::extendedASCII =
	"ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz1234567890?^~'-_.,;<>!\"#&()=` []{}";

TextBox::TextBox(const std::string& text, int maxLength)
:	GuiElement(true, true, 0, 0, 100, 18),
	text(text),
	done(0, 0, 0, 66, 38, ""),
	maxLength(maxLength)
{
}

TextBox::TextBox(Minecraft* mc, const Options::Option* option)
:	TextBox(mc->options.getStringValue(option))
{
	this->option = option;
	done.height = 26;
}

void TextBox::setFocus(Minecraft* mc) {
	if (focused || !canFocus()) return;
	focused = true;
	donePressed = false;
	fullScreen = mc->platform()->supportsTouchscreen();
	mc->platform()->showKeyboard();
}

bool TextBox::loseFocus(Minecraft* mc) {
	if (!focused) return false;
	focused = false;
	pending.clear();
	mc->platform()->hideKeyboard();
	if (option) {
		mc->options.set(option, text);
		text = mc->options.getStringValue(option);
	}
	return true;
}

void TextBox::render(Minecraft* mc, int mx, int my) {
	const ControlState state = getControlState(canFocus(), held, pointInside(mx, my));
	fill(x, y, x + width, y + height, tintColor(0xff676060, state));
	fill(x + 1, y + 1, x + width - 1, y + height - 1, tintColor(readOnly ? 0xff857772 : 0xff373535, state));
	if (readOnly) drawPadlock(x + width - 12, y + 5, 0xff524a49);

	const bool empty = text.empty() && !focused;
	std::string line = empty ? name : text;
	if (focused && getTimeMs() / 500 % 2 == 0) line += '_';

	// The end of a long line stays visible
	const int space = width - 10 - (focused ? mc->font->width("_") : readOnly ? 10 : 0);
	size_t start = 0;
	while (start < line.size() && mc->font->width(line.substr(start)) > space)
		FontGlyphs::next(line, start);
	mc->font->draw(line.substr(start), x + 5.f, y + 5.f, active && !empty ? 0xffffffff : 0xff808080);
}

void TextBox::drawPadlock(int x, int y, int color) {
	fill(x + 2, y, x + 5, y + 1, color);
	fill(x + 1, y + 1, x + 2, y + 3, color);
	fill(x + 5, y + 1, x + 6, y + 3, color);
	fill(x, y + 3, x + 7, y + 8, color);
}

void TextBox::topRender(Minecraft* mc, int xm, int ym) {
	if (!suppressOtherGUI()) return;
	const int screenWidth = mc->screen->width;
	done.msg = I18n::get("gui.done");
	done.x = screenWidth - done.width;

	fill(0, 0, screenWidth, mc->screen->height, 0xff000000);
	mc->font->draw(name, 5, 5, 0xffcccccc);
	fill(5, 20, done.x - 5, 37, 0xffffffff);
	fill(6, 21, done.x - 6, 36, 0xff000000);
	mc->font->draw(getTimeMs() / 1000 % 2 ? text + '_' : text, 10, 25, 0xffffffff);
	done.render(mc, xm, ym);
}

void TextBox::focusuedMouseClicked(Minecraft*, int x, int y, int) {
	donePressed = done.pointInside(x, y);
}

void TextBox::focusuedMouseReleased(Minecraft* mc, int x, int y, int) {
	if (donePressed && done.pointInside(x, y)) mc->screen->blurTextBox();
	donePressed = false;
}

void TextBox::keyPressed(Minecraft*, int key) {
	if (!focused || key != Keyboard::KEY_BACKSPACE) return;
	pending.clear();
	Util::utf8RemoveLast(text);
}

void TextBox::keyboardNewChar(Minecraft*, std::string value, bool) {
	pending += value;
	size_t pos = 0;
	while (pos < pending.size()) {
		const unsigned char first = pending[pos];
		const size_t bytes = first < 0xc0 ? 1 : first < 0xe0 ? 2 : first < 0xf0 ? 3 : 4;
		if (pending.size() - pos < bytes) break;

		const size_t begin = pos;
		const int code = FontGlyphs::next(pending, pos);
		if (code < 32 || code == 127 || code == 0xa7 || code == 0xfffd) continue;
		const std::string character = pending.substr(begin, pos - begin);
		if (!validChars.empty() && validChars.find(character) == std::string::npos) continue;
		if (Util::utf8Length(text) < maxLength) text += character;
	}
	pending.erase(0, pos);
}

void TextBox::setTextboxText(const std::string& value) {
	text.clear();
	pending.clear();
	keyboardNewChar(nullptr, value, false);
}
