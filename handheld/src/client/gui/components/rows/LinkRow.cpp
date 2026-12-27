#include "LinkRow.h"
#include "PlateSkin.h"
#include "../../Font.h"
#include "../../style/Colors.h"
#include "../../../Minecraft.h"

LinkRow::LinkRow(const Icon& icon, const std::string& text, const std::string& value)
    : Button(0, PlateHeight + Gap), text(text), value(value), icon(icon) {}

void LinkRow::renderBackground(Minecraft* minecraft, ControlState state) {
    PlateSkin::draw(minecraft, getPlate(), state);
}

void LinkRow::renderFace(Minecraft* minecraft, ControlState) {
    constexpr int IconX = 4, IconY = 3, TextX = 24, ValueMargin = 19, ArrowMargin = 11;
    const IntRectangle plate = getPlate();
    Icons::drawWithShadow(minecraft, icon, (float)(plate.x + IconX), (float)(plate.y + IconY), Colors::Soft);

    Font* font = minecraft->font;
    const int textY = plate.y + (plate.h - 8) / 2;
    const int left = plate.x + TextX, right = plate.right() - ValueMargin - font->width(value);
    drawString(font, value, right, textY, Colors::Dim);
    drawString(font, font->cutToWidth(text, (float)(right - 6 - left)), left, textY, Colors::White);
    Icons::drawWithShadow(minecraft, NewIcons::Next, (float)(plate.right() - ArrowMargin), (float)textY, Colors::Soft);
}
