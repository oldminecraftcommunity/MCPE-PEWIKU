#pragma once

#include "../../components/buttons/IconButton.h"

// A category at the side of the play screen. A number over its corner says that there is something new.
class PlayTabButton : public IconButton
{
public:
    explicit PlayTabButton(const Icon& icon);

    int count = 0; // not shown when it is zero

protected:
    void renderFace(Minecraft* minecraft, ControlState state) override;
};
