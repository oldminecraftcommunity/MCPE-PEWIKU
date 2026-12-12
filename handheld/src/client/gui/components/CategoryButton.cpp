#include "CategoryButton.h"
#include "../../Minecraft.h"

CategoryButton::CategoryButton(int id, Button** selectedButtonPtr)
:   ImageButton(id, ""),
    selectedButtonPtr(selectedButtonPtr)
{
}

void CategoryButton::init(Minecraft* minecraft, const IntRectangle& normal, const IntRectangle& pressed)
{
    skin.init(minecraft, normal, pressed);
}

void CategoryButton::renderBg(Minecraft* minecraft, int xm, int ym)
{
    const bool down = hovered(minecraft, xm, ym) || *selectedButtonPtr == this;
    skin.draw(ButtonBackground::getState(active, down, selected), x, y, width, height);
}

bool CategoryButton::isSecondImage(bool hovered)
{
    return false;
}

void CategoryButton::renderLabel(Minecraft* minecraft, bool hovered)
{
    const int color = ButtonBackground::getTextColor(ButtonBackground::getState(active, *selectedButtonPtr == this, selected));
    drawCenteredString(minecraft->font, msg, x + width / 2, y + (height - 8) / 2, color);
}
