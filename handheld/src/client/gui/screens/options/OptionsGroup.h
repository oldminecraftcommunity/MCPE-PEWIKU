#pragma once

#include "../../components/GuiElementContainer.h"
#include "../../../Options.h"
#include <string>

// Options under a common title
class OptionsGroup : public GuiElementContainer
{
public:
    explicit OptionsGroup(const std::string& titleId);

    // Skips a hidden option
    OptionsGroup& add(Minecraft* minecraft, const Options::Option* option);

    void setupPositions() override;
    void render(Minecraft* minecraft, int xm, int ym) override;

private:
    const std::string title;
};
