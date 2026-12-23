#pragma once

#include "../../components/LabeledRow.h"
#include "../../../Options.h"

class ToggleButton;

// An option with the control that fits its type
class OptionsItem : public LabeledRow
{
public:
    OptionsItem(Minecraft* minecraft, const Options::Option* option);
    void tick(Minecraft* minecraft) override;

private:
    const Options::Option* option;
    ToggleButton* toggle = nullptr; // if the option is turned on and off
};
