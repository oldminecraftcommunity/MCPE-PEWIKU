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

void CategoryButton::renderImage(Minecraft* minecraft, int xm, int ym)
{
    const bool held = active && hovered(minecraft, xm, ym);
    const ControlState state = getControlState(active, isChosen() && held, !isChosen() && selected);
    drawInState(state, [&] { drawImage(minecraft, held); });
}

void CategoryButton::renderLabel(Minecraft* minecraft, bool hovered)
{
    const bool down = active && (isChosen() || hovered);
    const ControlState state = getControlState(active, isChosen(), selected);
    drawLabel(minecraft, down, ButtonBackground::getTextColor(state, isChosen() && hovered));
}
