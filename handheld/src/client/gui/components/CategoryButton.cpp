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
    const bool down = isChosen() || hovered(minecraft, xm, ym);
    skin.draw(getControlState(active, down, selected), x, y, width, height);
}

bool CategoryButton::isSecondImage(bool hovered)
{
    return false;
}

void CategoryButton::renderLabel(Minecraft* minecraft, bool hovered)
{
    const bool down = active && (isChosen() || hovered);
    drawLabel(minecraft, down, ButtonBackground::getTextColor(getControlState(active, isChosen(), selected)));
}
