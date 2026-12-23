#include "GuiControl.h"

GuiControl* GuiControl::controlAt(int px, int py) {
    return active && visible && pointInside(px, py) ? this : nullptr;
}

ControlState GuiControl::getState(int xm, int ym) const {
    return getControlState(active, held && pointInside(xm, ym), selected, chosen);
}
