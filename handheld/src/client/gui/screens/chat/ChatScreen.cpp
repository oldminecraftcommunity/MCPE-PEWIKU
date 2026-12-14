#include "ChatScreen.h"
#include "../../Gui.h"
#include "../../../Minecraft.h"
#include "../../state/Chat.h"
#include "../../../player/LocalPlayer.h"
#include "../../../../AppPlatform.h"
#include "../../../../network/ChatText.h"
#include "../../../../platform/input/Keyboard.h"

static const int ActionSize = 20;
static const int HeaderHeight = 26;
static const int WheelStep = 15;

ChatScreen::ChatScreen()
:	back(1),
	hide(2),
	action(3),
	inputArea(4)
{
}

Chat& ChatScreen::chat() {
	return minecraft->gui.chat;
}

void ChatScreen::init() {
	chat().setOpen(true);
	hasSystemKeyboard = minecraft->platform()->supportsTouchscreen();
	input.setTextboxText(chat().draft);

	buttons = { &back, &hide, &action };
	if (hasSystemKeyboard) buttons.push_back(&inputArea);
	setKeyboardOpen(!hasSystemKeyboard);
}

void ChatScreen::removed() {
	input.loseFocus(minecraft);
	chat().draft = input.text;
	chat().setOpen(false);
}

void ChatScreen::setupPositions() {
	back.setMsg(minecraft, "gui.back", width);
	hide.setMsg(minecraft, "chatScreen.hide", width);
	const int margin = back.x;
	hide.x = back.x + back.width + margin;
	hide.toggled = chat().isHidden();

	layoutInput();
	showMessages();
}

void ChatScreen::layoutInput() {
	const int bottom = hasSystemKeyboard && input.focused ? height / 2 : height;
	input.layout(font, width - ActionSize, bottom);

	action.x = width - ActionSize;
	action.y = bottom - ActionSize;
	action.width = action.height = ActionSize;

	inputArea.x = input.x;
	inputArea.y = input.y;
	inputArea.width = input.width;
	inputArea.height = input.height;
}

void ChatScreen::showMessages() {
	shownRevision = chat().getRevision();
	messages.show(font, chat().getMessages(), IntRectangle(0, HeaderHeight, width, input.y - HeaderHeight));
}

void ChatScreen::inputChanged() {
	const int top = input.y;
	layoutInput();
	if (input.y != top) showMessages();
}

void ChatScreen::setKeyboardOpen(bool open) {
	if (open) input.setFocus(minecraft);
	else input.loseFocus(minecraft);

	const IntRectangle openKeyboard(36, 0, 13, 11), closeKeyboard(36, 9, 12, 8), send(48, 4, 12, 12);
	const IntRectangle& icon = !hasSystemKeyboard ? send : open ? closeKeyboard : openKeyboard;
	action.init(minecraft, "gui/spritesheet.png", icon, (float)icon.w, (float)icon.h);
	setupPositions();
}

void ChatScreen::updateEvents() {
	super::updateEvents();
	// The keys of a frame come before its characters, and the message needs the last ones
	if (isSendRequested) sendMessage();
	isSendRequested = false;
}

void ChatScreen::sendMessage() {
	const std::string text = ChatText::clean(input.text);
	input.setTextboxText("");
	if (!text.empty()) {
		chat().sent.add(text);
		minecraft->player->chat(text);
	}
	if (minecraft->useTouchscreen()) inputChanged();
	else minecraft->setScreen(NULL);
}

void ChatScreen::cancel() {
	input.setTextboxText("");
	minecraft->setScreen(NULL);
}

bool ChatScreen::handleBackEvent(bool isDown) {
	if (isDown) return true;
	if (hasSystemKeyboard && input.focused) setKeyboardOpen(false);
	else cancel();
	return true;
}

void ChatScreen::keyPressed(int key) {
	if (key == Keyboard::KEY_ESCAPE) {
		cancel();
	} else if (key == Keyboard::KEY_RETURN) {
		isSendRequested = true;
	} else {
		if (key == minecraft->options.keyMenuPrevious.key) chat().sent.older(input.text);
		else if (key == minecraft->options.keyMenuNext.key) chat().sent.newer(input.text);
		else input.keyPressed(minecraft, key);
		inputChanged();
	}
}

void ChatScreen::keyboardNewChar(char c) {
	if (!input.focused) return;
	input.keyboardNewChar(minecraft, std::string(1, c), false);
	inputChanged();
}

void ChatScreen::buttonClicked(Button* button) {
	if (button == &back) {
		cancel();
	} else if (button == &hide) {
		chat().setHidden(!chat().isHidden());
		hide.toggled = chat().isHidden();
	} else if (button == &inputArea) {
		setKeyboardOpen(true);
	} else if (button == &action) {
		if (hasSystemKeyboard) setKeyboardOpen(!input.focused);
		else sendMessage();
	}
}

void ChatScreen::mouseScrolled(int, int, int scrollDelta) {
	messages.scrollBy(scrollDelta * WheelStep);
}

void ChatScreen::tick() {
	if (shownRevision != chat().getRevision()) showMessages();
	messages.tick(minecraft);
}

void ChatScreen::render(int xm, int ym, float a) {
	renderBackground();
	messages.render(minecraft, xm, ym);
	input.render(minecraft, xm, ym);
	super::render(xm, ym, a);
}
