#include "ValueRow.h"
#include "../PlayerFace.h"
#include "../../Font.h"
#include "../../style/Colors.h"
#include "../../../Minecraft.h"

ValueRow::ValueRow(const std::string& text, const std::string& value, bool hasFace)
    : GuiElement(0, Height),
      text(text),
      value(value),
      color(hasFace ? Colors::White : Colors::Soft),
      hasFace(hasFace) {}

void ValueRow::render(Minecraft* minecraft, int, int) {
    Font* font = minecraft->font;
    const int top = y + (height - 8) / 2;
    int left = x + leftInset, right = x + width - rightInset;
    if (hasFace) {
        constexpr int FaceSpace = 18;
        PlayerFace::draw(minecraft, left, y + (height - PlayerFace::Size) / 2);
        left += FaceSpace;
    }
    constexpr int Between = 6;
    const int valueWidth = font->width(value);
    if (!isValueSpare || font->width(text) <= right - valueWidth - Between - left) {
        right -= valueWidth;
        drawString(font, value, right, top, Colors::Dim);
        right -= Between;
    }
    const std::string shown = font->cutToWidth(text, (float)(right - left));
    drawString(font, shown, left, top, color);
}
