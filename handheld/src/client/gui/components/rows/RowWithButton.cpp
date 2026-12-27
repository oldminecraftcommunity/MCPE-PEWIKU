#include "RowWithButton.h"
#include "../buttons/TextButton.h"

constexpr int RowHeight = 22;

RowWithButton::RowWithButton(GuiElement* content, TextButton* button, int buttonWidth, const Spaces& spaces)
    : content(addChild(content)), button(addChild(button)), spaces(spaces) {
    this->button.width = buttonWidth;
    this->button.height = RowHeight;
}

void RowWithButton::setupPositions() {
    height = spaces.above + RowHeight + spaces.below;
    button.x = x + width - spaces.inset - button.width;
    button.y = y + spaces.above;
    const int left = x + spaces.inset;
    content.setArea(IntRectangle(left, button.y, button.x - spaces.gap - left, RowHeight));
    content.setupPositions();
}
