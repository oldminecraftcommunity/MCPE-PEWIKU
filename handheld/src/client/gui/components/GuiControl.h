#pragma once

#include "GuiElement.h"
#include "../style/ControlState.h"
#include <memory>

// Something that the player presses, drags or types into. The screen finds it under the pointer.
class GuiControl : public GuiElement
{
public:
    using GuiElement::GuiElement;

    // For the screen, which can outlive a control: the pointer is empty after the control is gone
    std::weak_ptr<GuiControl> getWeakPointer() const { return self; }

    GuiControl* controlAt(int x, int y) override;
    bool owns(const GuiControl& control) const override { return &control == this; }
    void collectControls(std::vector<GuiControl*>& order) override { order.push_back(this); }

    virtual void press(Minecraft* minecraft) { held = true; }
    virtual void release(Minecraft* minecraft) { held = false; }
    // The control was pressed and released, or chosen with the keys
    virtual void click(Minecraft* minecraft) {}
    // The list under such a control does not scroll while it is held
    virtual bool takesDrags() const { return false; }

    ControlState getState(int xm, int ym) const;

    bool active = true;
    bool held = false;     // a press that started here has not ended yet
    bool selected = false; // under the pointer or reached with the arrow keys
    bool chosen = false;   // the one of several that is in use

private:
    const std::shared_ptr<GuiControl> self{this, [](GuiControl*) {}};
};
