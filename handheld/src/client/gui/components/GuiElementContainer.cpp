#include "GuiElementContainer.h"

void GuiElementContainer::tick(Minecraft* minecraft) {
    for (auto& child : children)
        child->tick(minecraft);
}

void GuiElementContainer::render(Minecraft* minecraft, int xm, int ym) {
    for (auto& child : children)
        child->render(minecraft, xm, ym);
}

GuiControl* GuiElementContainer::controlAt(int x, int y) {
    for (auto& child : children) {
        if (!child->visible) continue;
        if (GuiControl* control = child->controlAt(x, y)) return control;
    }
    return nullptr;
}

void GuiElementContainer::collectControls(std::vector<GuiControl*>& order) {
    for (auto& child : children)
        if (child->visible) child->collectControls(order);
}

bool GuiElementContainer::owns(const GuiControl& control) const {
    for (auto& child : children)
        if (child->owns(control)) return true;
    return false;
}
