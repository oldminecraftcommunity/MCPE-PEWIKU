#pragma once

#include "GuiControl.h"
#include "GuiElementContainer.h"
#include <string>

// A row of a list: a text on the left, its control on the right
class LabeledRow : public GuiElementContainer
{
public:
    LabeledRow(const std::string& label, int labelColor, GuiControl* control);

    void setupPositions() override;
    void render(Minecraft* minecraft, int xm, int ym) override;

protected:
    std::string label;

    GuiControl& control;

private:
    const int labelColor;
};
