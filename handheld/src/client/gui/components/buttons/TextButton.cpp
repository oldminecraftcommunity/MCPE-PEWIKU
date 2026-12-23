#include "TextButton.h"
#include "../../Font.h"
#include "../../../Minecraft.h"

TextButton::TextButton(const std::string& msg, ButtonColor color) : Button(66, DefaultHeight), msg(msg), color(color) {}

void TextButton::renderBackground(Minecraft* minecraft, ControlState state) {
    ButtonSkin::draw(minecraft, getArea(), state, color);
}

void TextButton::renderFace(Minecraft* minecraft, ControlState state) {
    constexpr int Padding = 3;
    Font* font = minecraft->font;
    const std::string label = font->cutToWidth(msg, (float)(width - 2 * Padding));
    drawCenteredString(
        font, label, x + width / 2, y + (height - 8) / 2 + (isDown(state) ? 1 : 0),
        ButtonSkin::getTextColor(state, color)
    );
}
