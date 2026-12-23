#include "ChatScreen.h"
#include "../../Gui.h"
#include "../../../Minecraft.h"
#include "../../state/Chat.h"
#include "../../../player/LocalPlayer.h"
#include "../../../../AppPlatform.h"
#include "../../../../network/ChatText.h"
#include "../../../../platform/input/Keyboard.h"

constexpr int ActionSize = 20;
constexpr int HeaderHeight = 26;
constexpr int Margin = 4;

ChatScreen::ChatScreen()
    : back("gui.back"), hide("chatScreen.hide"), action(Icons::SendMessage, ActionSize, ActionSize) {
    back.onClick = [this] { cancel(); };
    hide.onClick = [this] {
        chat().setHidden(!chat().isHidden());
        hide.chosen = chat().isHidden();
    };
    action.onClick = [this] {
        if (hasSystemKeyboard)
            setKeyboardOpen(!input.focused);
        else
            sendMessage();
    };
    inputArea.onClick = [this] { setKeyboardOpen(true); };
    buttons = {&back, &hide, &action};
    list = &messages;
}

Chat& ChatScreen::chat() {
    return minecraft->gui.chat;
}

void ChatScreen::init() {
    chat().setOpen(true);
    hasSystemKeyboard = minecraft->platform()->supportsTouchscreen();
    input.setText(chat().draft);

    if (hasSystemKeyboard) buttons.push_back(&inputArea);
    setKeyboardOpen(!hasSystemKeyboard);
}

void ChatScreen::removed() {
    input.loseFocus(minecraft);
    chat().draft = input.text;
    chat().setOpen(false);
}

void ChatScreen::setupPositions() {
    back.translate(*font);
    hide.translate(*font);
    back.x = back.y = hide.y = Margin;
    hide.x = back.x + back.width + Margin;
    hide.chosen = chat().isHidden();

    layoutInput();
    showMessages();
}

void ChatScreen::layoutInput() {
    const int bottom = hasSystemKeyboard && input.focused ? height / 2 : height;
    input.layout(font, width - ActionSize, bottom);

    action.x = width - ActionSize;
    action.y = bottom - ActionSize;

    inputArea.setArea(input.getArea());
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
    if (open)
        input.setFocus(minecraft);
    else
        input.loseFocus(minecraft);

    if (hasSystemKeyboard) action.icon = open ? Icons::CloseKeyboard : Icons::OpenKeyboard;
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
    input.setText("");
    if (!text.empty()) {
        chat().sent.add(text);
        minecraft->player->chat(text);
    }
    if (minecraft->useTouchscreen())
        inputChanged();
    else
        minecraft->setScreen(nullptr);
}

void ChatScreen::cancel() {
    input.setText("");
    minecraft->setScreen(nullptr);
}

bool ChatScreen::handleBackEvent(bool isDown) {
    if (isDown) return true;
    if (hasSystemKeyboard && input.focused)
        setKeyboardOpen(false);
    else
        cancel();
    return true;
}

void ChatScreen::keyPressed(int key) {
    if (key == Keyboard::KEY_ESCAPE) {
        cancel();
    } else if (key == Keyboard::KEY_RETURN) {
        isSendRequested = true;
    } else {
        if (key == minecraft->options.keyMenuPrevious.key)
            chat().sent.older(input.text);
        else if (key == minecraft->options.keyMenuNext.key)
            chat().sent.newer(input.text);
        else
            input.keyPressed(key);
        inputChanged();
    }
}

void ChatScreen::keyboardNewChar(char c) {
    if (!input.focused) return;
    input.keyboardNewChar(c);
    inputChanged();
}

void ChatScreen::tick() {
    if (shownRevision != chat().getRevision()) showMessages();
    super::tick();
}

void ChatScreen::render(int xm, int ym, float a) {
    renderBackground();
    input.render(minecraft, xm, ym);
    super::render(xm, ym, a);
}
