#include "CraftingCategoryButton.h"
#include "../../style/ButtonSkin.h"
#include "../../style/Frames.h"
#include "../../style/Colors.h"

CraftingCategoryButton::CraftingCategoryButton(const Icon& icon) : IconButton(icon, Size + GapToList, Size) {}

void CraftingCategoryButton::renderBackground(Minecraft* minecraft, ControlState state) {
    if (!chosen) {
        ButtonSkin::draw(minecraft, getFace(), state);
        return;
    }
    // Without its right side the frame and the bottom of the list become one
    const int border = Frames::Border;
    Frames::draw(
        minecraft, NewFrames::List, IntRectangle(x, y, width + border, height), Frames::Parts::WithoutRightSide
    );
    fill(x + border, y + border, x + width + border, y + height - border, Colors::ListBottom);
}

void CraftingCategoryButton::renderFace(Minecraft* minecraft, ControlState state) {
    const ControlState iconState = isDown(state) ? ControlState::Normal : state;
    Icons::draw(minecraft, icon, getFace(), iconState, state == ControlState::Pressed ? PressedScale : 1);
}
