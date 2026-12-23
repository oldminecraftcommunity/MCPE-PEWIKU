#pragma once

#include "Button.h"
#include "../../style/ButtonSkin.h"
#include <string>

class TextButton : public Button
{
public:
    static constexpr int DefaultHeight = 26;

    explicit TextButton(const std::string& msg = "", ButtonColor color = ButtonColor::Grey);

    std::string msg;
    ButtonColor color;

protected:
    void renderBackground(Minecraft* minecraft, ControlState state) override;
    void renderFace(Minecraft* minecraft, ControlState state) override;
};
