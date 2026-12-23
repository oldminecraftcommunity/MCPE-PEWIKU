#pragma once

#include "Button.h"
#include "../../style/Icons.h"

class IconButton : public Button
{
public:
    explicit IconButton(const Icon& icon, int width = 0, int height = 0);

    Icon icon;

protected:
    void renderBackground(Minecraft* minecraft, ControlState state) override;
    void renderFace(Minecraft* minecraft, ControlState state) override;
};
