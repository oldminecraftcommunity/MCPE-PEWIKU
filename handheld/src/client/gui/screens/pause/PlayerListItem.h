#pragma once

#include "../../components/GuiElement.h"
#include <string>

// The name of a player
class PlayerListItem : public GuiElement
{
public:
    PlayerListItem(const std::string& name, bool isLocal);
    void render(Minecraft* minecraft, int xm, int ym) override;

private:
    const std::string name;
    const bool isLocal;
};
