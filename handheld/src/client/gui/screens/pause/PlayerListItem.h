#pragma once

#include "../../components/buttons/Button.h"
#include <string>

// A player in the list of the pause screen. The own name is quiet.
class PlayerListItem : public Button
{
public:
    PlayerListItem(const std::string& name, bool isSelf);

protected:
    void renderBackground(Minecraft* minecraft, ControlState state) override;
    void renderFace(Minecraft* minecraft, ControlState state) override;

private:
    const std::string name;
    const bool isSelf;
};
