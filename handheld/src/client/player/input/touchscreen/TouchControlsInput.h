#pragma once

#include "../KeyboardInput.h"
#include "TouchControls.h"
#include "../../../gui/hud/StickMotion.h"
#include "../../../gui/hud/TouchKeys.h"

class Minecraft;
class Options;

// Moves the player by TouchControls. A device with a touch screen may have a keyboard too
class TouchControlsInput : public IMoveInput
{
public:
    TouchControlsInput(Minecraft* minecraft, Options* options);

    // For the present window and options
    static TouchControlsLayout makeLayout(Minecraft& minecraft);

    void onConfigChanged(const Config& config) override;
    void tick(Player* player) override;
    void render(float a) override;
    void setKey(int key, bool isDown) override { keyboard.setKey(key, isDown); }
    void releaseAllKeys() override;

    const TouchControls& getControls() const { return controls; }

private:
    void openScreens();
    // Each frame, by the present places of the fingers
    void moveStick();

    Minecraft* minecraft;
    Options* options;
    KeyboardInput keyboard;
    TouchControls controls;
    TouchKeys keys;
    StickMotion stick;
    double stickTime = 0; // of the last frame
};
