#include "PlayTabButton.h"
#include "../../Font.h"
#include "../../style/GuiColors.h"
#include "../../../Minecraft.h"

PlayTabButton::PlayTabButton(const Icon& icon) : IconButton(icon) {}

void PlayTabButton::renderFace(Minecraft* minecraft, ControlState state) {
    IconButton::renderFace(minecraft, state);
    if (count <= 0) return;
    const std::string number = std::to_string(count);
    const int badgeWidth = minecraft->font->width(number) + 3, badgeHeight = 10;
    const int left = x + width - 1 - badgeWidth, top = y + 1;
    fill(left, top, left + badgeWidth, top + badgeHeight, GuiColors::Badge);
    minecraft->font->draw(number, left + 2.0f, top + 1.0f, GuiColors::White);
}
