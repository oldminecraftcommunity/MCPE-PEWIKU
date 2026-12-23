#pragma once

#include "GuiControl.h"
#include "../../Options.h"
#include <vector>

// Changes an option while it is dragged
class Slider : public GuiControl
{
public:
    Slider(Minecraft* minecraft, const Options::Option* option, float minimum, float maximum);
    Slider(Minecraft* minecraft, const Options::Option* option, const std::vector<int>& steps);

    void render(Minecraft* minecraft, int xm, int ym) override;
    void tick(Minecraft* minecraft) override;
    void press(Minecraft* minecraft) override;
    void release(Minecraft* minecraft) override;
    bool takesDrags() const override { return true; }

private:
    void followPointer(Minecraft* minecraft);
    void snapToStep(Minecraft* minecraft);
    void showStep(Minecraft* minecraft);

    const Options::Option* option;
    std::vector<int> steps; // empty for a continuous option
    float minimum = 0, maximum = 1;
    float percentage = 0;
};
