#include "LabeledRow.h"
#include "../Font.h"
#include "../../Minecraft.h"

LabeledRow::LabeledRow(const std::string& label, int labelColor, GuiControl* control)
    : label(label), control(addChild(control)), labelColor(labelColor) {}

void LabeledRow::setupPositions() {
    control.x = x + width - control.width;
    control.y = y;
    height = control.height;
}

void LabeledRow::render(Minecraft* minecraft, int xm, int ym) {
    constexpr int Gap = 4;
    Font* font = minecraft->font;
    const float space = (float)(width - control.width - Gap);
    drawString(font, font->cutToWidth(label, space), x, y + (height - 8) / 2, labelColor);
    GuiElementContainer::render(minecraft, xm, ym);
}
