#pragma once

#include "../GuiComponent.h"
#include "../IntRectangle.h"
#include <vector>

class GuiControl;
class Minecraft;

// A part of a screen: a control, a row of a list or something to look at
class GuiElement : public GuiComponent
{
public:
    explicit GuiElement(int width = 0, int height = 0);

    virtual void tick(Minecraft* minecraft) {}
    virtual void render(Minecraft* minecraft, int xm, int ym) {}
    // Places the parts of the element; its own place and width are known. A row of a list sets its height here.
    virtual void setupPositions() {}

    // What a press at this point belongs to
    virtual GuiControl* controlAt(int x, int y) { return nullptr; }
    virtual bool owns(const GuiControl& control) const { return false; }
    // Adds the controls that the keys can press, from top to bottom: for Screen::tabOrder
    virtual void collectControls(std::vector<GuiControl*>& order) {}

    bool pointInside(int x, int y) const { return getArea().contains(x, y); }
    IntRectangle getArea() const { return IntRectangle(x, y, width, height); }
    void setArea(const IntRectangle& area);

    bool visible = true;
    int x = 0, y = 0;
    int width, height;
};
