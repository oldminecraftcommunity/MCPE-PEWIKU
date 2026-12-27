#include "ChatScreen.h"
#include "../../Gui.h"
#include "../../state/Chat.h"
#include "../../style/Colors.h"
#include "../../../Minecraft.h"
#include "../../../player/LocalPlayer.h"
#include "../../../../AppPlatform.h"
#include "../../../../locale/I18n.h"
#include "../../../../network/ChatText.h"
#include "../../../../platform/input/Keyboard.h"
#include "../../../../platform/input/Mouse.h"
#include "../../../../world/settings/WorldSettings.h"

constexpr int MaxTextLength = 256;

ChatScreen::ChatScreen(bool isFromServer) : close(Icons::Close), send(Icons::Send), input("", MaxTextLength) {
    eye.onClick = [this] {
        chat().setHidden(!chat().isHidden());
        eye.isOpen = !chat().isHidden();
    };
    close.onClick = [this] { cancel(); };
    send.color = ButtonColor::Green;
    send.onClick = [this] { sendMessage(); };
    server.chosen = isFromServer;
    server.onClick = [this] { server.chosen = !server.chosen; };
    newMessages.visible = false;
    newMessages.onClick = [this] { messages.scrollToEnd(); };
    inputArea.onClick = [this] { setKeyboardOpen(true); };
    input.hint = I18n::get("chatScreen.hint");
    list = &messages;
}

Chat& ChatScreen::chat() {
    return minecraft->gui.chat;
}

WorldSettings* ChatScreen::getManagedWorld() {
    WorldSettings* world = minecraft->getWorldSettings();
    return world && world->canEdit() ? world : nullptr;
}

void ChatScreen::init() {
    chat().setOpen(true);
    hasSystemKeyboard = minecraft->platform()->supportsTouchscreen();
    input.setText(chat().draft);
    eye.isOpen = !chat().isHidden();

    buttons = {&eye, &close, &send, &server, &newMessages};
    if (hasSystemKeyboard) buttons.push_back(&inputArea);
    setKeyboardOpen(!hasSystemKeyboard);
}

void ChatScreen::removed() {
    input.loseFocus(minecraft);
    chat().draft = input.text;
    chat().setOpen(false);
}

int ChatScreen::getBottom() const {
    return hasSystemKeyboard && input.focused ? height / 2 : height;
}

void ChatScreen::setupPositions() {
    server.visible = getManagedWorld() != nullptr;
    const int bottom = getBottom();
    const int serverWidth = server.visible ? font->width(server.msg) : 0;
    const int noteWidth = font->width(I18n::get("chatScreen.hidden"));
    input.width = ChatLayout::calculate(width, bottom, serverWidth, noteWidth).field.w;
    input.wrap(*font, ChatLayout::maxFieldLines(bottom));
    layout = ChatLayout::calculate(width, bottom, serverWidth, noteWidth, input.height);

    eye.setArea(layout.eye);
    close.setArea(layout.close);
    send.setArea(layout.send);
    server.setArea(layout.server);
    input.setArea(layout.field);
    inputArea.setArea(layout.field);
    send.active = !input.text.empty();
    showMessages();
}

void ChatScreen::showMessages() {
    shownRevision = chat().getRevision();
    messages.show(*font, chat().getMessages(), layout);
    showNewCount();
}

void ChatScreen::showNewCount() {
    chat().setAtEnd(messages.isAtEnd());
    const int count = chat().countNew();
    newMessages.visible = count > 0;
    if (count == 0) return;
    newMessages.msg = I18n::format("chatScreen.new", {std::to_string(count)});
    newMessages.setArea(layout.newButton(font->width(newMessages.msg)));
}

void ChatScreen::inputChanged() {
    const int lastHeight = input.height;
    input.wrap(*font, ChatLayout::maxFieldLines(getBottom()));
    send.active = !input.text.empty();
    if (input.height != lastHeight) setupPositions();
}

void ChatScreen::setKeyboardOpen(bool open) {
    if (open)
        input.setFocus(minecraft);
    else
        input.loseFocus(minecraft);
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
        WorldSettings* world = server.chosen ? getManagedWorld() : nullptr;
        if (world)
            world->say(text);
        else
            minecraft->player->chat(text);
        messages.scrollToEnd();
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

void ChatScreen::mouseClicked(const MouseAction& event) {
    const float y = Gui::scale.toGui(event.y);
    // A touch of the messages takes the keyboard away
    if (hasSystemKeyboard && input.focused && y < layout.messages.bottom() &&
        !eye.pointInside(Gui::scale.pixelAt(event.x), Gui::scale.pixelAt(event.y))) {
        setKeyboardOpen(false);
        return;
    }
    super::mouseClicked(event);
}

void ChatScreen::tick() {
    super::tick();
    // The host can give the rights or take them while the chat is open
    if (server.visible != (getManagedWorld() != nullptr))
        setupPositions();
    else if (shownRevision != chat().getRevision())
        showMessages();
    else
        showNewCount();
}

void ChatScreen::render(int xm, int ym, float a) {
    fill(0, 0, width, height, ChatColors::Open);
    super::render(xm, ym, a);
    input.render(minecraft, xm, ym);
    if (eye.isOpen) return;
    constexpr int NoteInset = 5, NoteTextTop = 2;
    fill(layout.hiddenNote, ChatColors::InGame);
    drawString(
        font, I18n::get("chatScreen.hidden"), layout.hiddenNote.x + NoteInset, layout.hiddenNote.y + NoteTextTop,
        Colors::White
    );
}
