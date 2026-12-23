#include "GuiElement.h"

GuiElement::GuiElement(int width, int height) : width(width), height(height) {}

void GuiElement::setArea(const IntRectangle& area) {
    x = area.x;
    y = area.y;
    width = area.w;
    height = area.h;
}
