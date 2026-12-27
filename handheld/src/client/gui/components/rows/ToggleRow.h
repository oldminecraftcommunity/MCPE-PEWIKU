#pragma once

#include "../buttons/Button.h"
#include <string>

// An option that is turned on and off by a press on any place of the row. Turns over before it calls onClick.
class ToggleRow : public Button
{
public:
    static constexpr int DefaultHeight = 22, HeightInGroup = 21;

    explicit ToggleRow(const std::string& text, bool isOn = false);
    void click(Minecraft* minecraft) override;

    std::string text;
    bool isOn;
    int leftInset = 0, rightInset = 0; // of the text and of the switch

protected:
    void renderFace(Minecraft* minecraft, ControlState state) override;
};
