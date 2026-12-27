#include "HeaderButton.h"
#include "../../Font.h"
#include "../../../Minecraft.h"
#include "../../../../locale/I18n.h"

constexpr int Margin = 6, IconGap = 5; // next to an icon

HeaderButton::HeaderButton(const std::string& textId, ButtonColor color, int textSpace)
    : TextButton("", color), textId(textId), textSpace(textSpace) {
    height = Height;
}

HeaderButton::HeaderButton(const Icon& icon, const std::string& textId, int iconWidth) : HeaderButton(textId) {
    this->icon = icon;
    this->iconWidth = iconWidth;
}

void HeaderButton::translate(Font& font) {
    if (textId.empty()) {
        width = height;
        return;
    }
    msg = I18n::get(textId);
    width = font.width(msg) + (icon ? iconWidth + IconGap + 2 * Margin : textSpace);
}

void HeaderButton::renderFace(Minecraft* minecraft, ControlState state) {
    if (!icon) {
        TextButton::renderFace(minecraft, state);
        return;
    }
    if (msg.empty()) {
        Icons::draw(minecraft, *icon, getArea(), state);
        return;
    }
    const int down = isDown(state) ? 1 : 0, color = ButtonSkin::getTextColor(state, this->color);
    const int iconX = x + Margin + (iconWidth - icon->rect.w) / 2, iconY = y + (height - icon->rect.h) / 2;
    Icons::drawWithShadow(minecraft, *icon, (float)iconX, (float)(iconY + down), color);
    drawString(minecraft->font, msg, x + Margin + iconWidth + IconGap, y + (height - 8) / 2 + down, color);
}
