#include "SectionTitle.h"
#include "../buttons/HeaderButton.h"
#include "../../Font.h"
#include "../../style/Colors.h"
#include "../../../Minecraft.h"

constexpr int Height = 15, HeightWithButton = 23;
constexpr int TextInset = 2, LineGap = 7;

SectionTitle::SectionTitle(const std::string& text, int spaceAbove) : text(text), spaceAbove(spaceAbove) {}

void SectionTitle::setButton(Font& font, HeaderButton* newButton) {
    button = &addChild(newButton);
    button->translate(font);
}

void SectionTitle::setupPositions() {
    height = spaceAbove + (button ? HeightWithButton : Height);
    if (!button) return;
    button->x = x + width - button->width;
    button->y = y + spaceAbove;
}

void SectionTitle::render(Minecraft* minecraft, int xm, int ym) {
    Font* font = minecraft->font;
    const int top = y + spaceAbove + (button ? 6 : 2);
    const int left = x + TextInset;
    int right = button ? button->x : x + width - TextInset;
    if (!value.empty()) {
        right -= font->width(value);
        drawString(font, value, right, top, Colors::Dim);
    }
    if (button || !value.empty()) right -= LineGap;
    const std::string name = font->cutToWidth(text, (float)(right - left));
    drawString(font, name, left, top, Colors::White);
    const int lineX = left + font->width(name) + LineGap;
    if (lineX < right) fill(lineX, top + 4, right, top + 5, Colors::Section);
    GuiElementContainer::render(minecraft, xm, ym);
}
