#pragma once

#include "Button.h"

// Turns over before it calls onClick
class ToggleButton : public Button
{
public:
    explicit ToggleButton(bool isOn = false);
    void click(Minecraft* minecraft) override;

    bool isOn;

protected:
    void renderFace(Minecraft* minecraft, ControlState state) override;
};
