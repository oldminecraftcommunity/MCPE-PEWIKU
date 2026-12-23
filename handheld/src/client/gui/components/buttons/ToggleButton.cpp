#include "ToggleButton.h"
#include "../../style/Sheet.h"
#include "../../../Minecraft.h"
#include "../../../renderer/Textures.h"

ToggleButton::ToggleButton(bool isOn) : Button(38, 20), isOn(isOn) {}

void ToggleButton::click(Minecraft* minecraft) {
    isOn = !isOn;
    Button::click(minecraft);
}

void ToggleButton::renderFace(Minecraft* minecraft, ControlState state) {
    minecraft->textures->loadAndBindTexture(Sheets::Touch.name);
    drawInState(state, [&] { blit(x, y, isOn ? 198 : 160, 206, width, height); });
}
