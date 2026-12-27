#include "IconButton.h"

IconButton::IconButton(const Icon& icon, int width, int height) : Button(width, height), icon(icon) {}

void IconButton::renderBackground(Minecraft* minecraft, ControlState state) {
    ButtonSkin::draw(minecraft, getArea(), state, color);
}

void IconButton::renderFace(Minecraft* minecraft, ControlState state) {
    Icons::draw(minecraft, icon, getArea(), state);
}
