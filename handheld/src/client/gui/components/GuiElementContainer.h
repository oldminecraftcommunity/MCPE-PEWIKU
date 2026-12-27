#pragma once

#include "GuiElement.h"
#include <memory>
#include <vector>

class GuiElementContainer : public GuiElement
{
public:
    // Owns the child from now on
    template <class Element> Element& addChild(Element* child) {
        children.emplace_back(child);
        return *child;
    }
    void clearAll() { children.clear(); }

    void tick(Minecraft* minecraft) override;
    void render(Minecraft* minecraft, int xm, int ym) override;
    GuiControl* controlAt(int x, int y) override;
    bool owns(const GuiControl& control) const override;
    void collectControls(std::vector<GuiControl*>& order) override;

protected:
    std::vector<std::unique_ptr<GuiElement>> children;
};
