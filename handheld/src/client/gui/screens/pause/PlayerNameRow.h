#pragma once

#include "../../components/buttons/Button.h"
#include <string>

// A player in the list of the pause screen: a touch opens the card of this one. The own name is quiet.
class PlayerNameRow : public Button
{
public:
    PlayerNameRow(const std::string& name, bool isSelf);

protected:
    void renderBackground(Minecraft* minecraft, ControlState state) override;
    void renderFace(Minecraft* minecraft, ControlState state) override;

private:
    const std::string name;
    const bool isSelf;
};
