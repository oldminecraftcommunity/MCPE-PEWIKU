#pragma once

#include "../../GuiComponent.h"
#include <string>

// The name of the item under the pointer, on a small plate next to the pointer
class NameTag : public GuiComponent
{
public:
    void render(Minecraft* minecraft, const std::string& name);
};
