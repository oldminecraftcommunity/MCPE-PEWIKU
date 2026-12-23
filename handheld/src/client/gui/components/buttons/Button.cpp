#include "Button.h"
#include "../../../Minecraft.h"
#include "../../../sound/SoundEngine.h"

Button::Button(int width, int height) : GuiControl(width, height) {}

void Button::render(Minecraft* minecraft, int xm, int ym) {
    if (!visible) return;
    const ControlState state = getState(xm, ym);
    renderBackground(minecraft, state);
    renderFace(minecraft, state);
}

void Button::click(Minecraft* minecraft) {
    minecraft->soundEngine->playUI("random.click", 1, 1);
    // The action can destroy the button
    const std::function<void()> action = onClick;
    if (action) action();
}
