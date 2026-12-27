#pragma once

#include "../KeyboardInput.h"
#include "TouchControls.h"

class Minecraft;
class Options;

// Moves the player by TouchControls. A device with a touch screen may have a keyboard too
class TouchControlsInput : public IMoveInput
{
public:
    TouchControlsInput(Minecraft* minecraft, Options* options);

    void onConfigChanged(const Config& config) override;
    void tick(Player* player) override;
    void setKey(int key, bool isDown) override { keyboard.setKey(key, isDown); }
    void releaseAllKeys() override;

    const TouchControls& getControls() const { return controls; }

private:
    TouchControlsLayout makeLayout() const;
    void openScreens();

    Minecraft* minecraft;
    Options* options;
    KeyboardInput keyboard;
    TouchControls controls;
};
