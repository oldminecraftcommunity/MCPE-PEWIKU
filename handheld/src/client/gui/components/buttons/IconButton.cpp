#include "IconButton.h"
#include "../../style/ButtonSkin.h"

IconButton::IconButton(const Icon& icon, int width, int height) : Button(width, height), icon(icon) {}

void IconButton::renderBackground(Minecraft* minecraft, ControlState state) {
    ButtonSkin::draw(minecraft, getArea(), state);
}

void IconButton::renderFace(Minecraft* minecraft, ControlState state) {
    Icons::draw(minecraft, icon, getArea(), state);
}
