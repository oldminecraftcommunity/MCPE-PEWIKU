#include "ChatButtons.h"
#include "ChatLayout.h"
#include "../../style/Colors.h"
#include "../../style/Frames.h"
#include "../../style/Icons.h"
#include "../../../Minecraft.h"
#include "../../../../network/ChatText.h"

ChatEyeButton::ChatEyeButton() : IconButton(NewIcons::Eye, ChatLayout::ButtonSize, ChatLayout::ButtonSize) {}

void ChatEyeButton::renderFace(Minecraft* minecraft, ControlState state) {
    const int left = x + (width - icon.rect.w) / 2, top = y + (height - icon.rect.h) / 2 + (isDown(state) ? 1 : 0);
    Icons::drawEye(minecraft, (float)left, (float)top, isOpen, Colors::White);
}

ServerSwitch::ServerSwitch() : TextButton(ChatText::ServerName) {
    height = ChatLayout::ButtonSize;
}

void ServerSwitch::renderBackground(Minecraft* minecraft, ControlState state) {
    if (chosen)
        Frames::draw(minecraft, NewFrames::RowChosen, getArea());
    else
        TextButton::renderBackground(minecraft, state);
}

void ServerSwitch::renderFace(Minecraft* minecraft, ControlState state) {
    const int color = chosen ? ChatColors::Server : ButtonSkin::getTextColor(state);
    drawCenteredString(minecraft->font, msg, x + width / 2, y + (height - 8) / 2, color);
}

void NewMessagesButton::renderFace(Minecraft* minecraft, ControlState state) {
    constexpr int TextX = 7, ArrowMargin = 14;
    const int top = y + (height - 8) / 2 + (isDown(state) ? 1 : 0), color = ButtonSkin::getTextColor(state);
    drawString(minecraft->font, msg, x + TextX, top, color);
    Icons::drawWithShadow(minecraft, NewIcons::Down, (float)(x + width - ArrowMargin), top + 2.0f, color);
}
