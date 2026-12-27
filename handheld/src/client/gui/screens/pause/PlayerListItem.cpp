#include "PlayerListItem.h"
#include "PauseScreenLayout.h"
#include "../../Font.h"
#include "../../components/PlayerFace.h"
#include "../../style/Colors.h"
#include "../../style/Frames.h"
#include "../../../Minecraft.h"

static bool isTouched(ControlState state) {
    return state == ControlState::Hovered || state == ControlState::Pressed;
}

PlayerListItem::PlayerListItem(const std::string& name, bool isSelf)
    : Button(0, PauseScreenLayout::PlayerHeight), name(name), isSelf(isSelf) {}

void PlayerListItem::renderBackground(Minecraft*, ControlState state) {
    if (isTouched(state)) fill({x + Frames::Border, y, width - 2 * Frames::Border, height}, Colors::RowHover);
}

void PlayerListItem::renderFace(Minecraft* minecraft, ControlState state) {
    constexpr int FaceX = 6, FaceY = 2, TextX = 23, TextY = 4;
    PlayerFace::draw(minecraft, x + FaceX, y + FaceY);
    Font* font = minecraft->font;
    const int color = isSelf && !isTouched(state) ? (int)Colors::Dim : Colors::White;
    drawString(font, font->cutToWidth(name, (float)(width - TextX - FaceX)), x + TextX, y + TextY, color);
}
