#include "PlayerNameRow.h"
#include "PauseMenuLayout.h"
#include "../../Font.h"
#include "../../components/PlayerFace.h"
#include "../../style/Colors.h"
#include "../../style/Frames.h"
#include "../../../Minecraft.h"

PlayerNameRow::PlayerNameRow(const std::string& name, bool isSelf)
    : Button(0, PauseMenuLayout::PlayerHeight), name(name), isSelf(isSelf) {}

void PlayerNameRow::renderBackground(Minecraft*, ControlState state) {
    if (state == ControlState::Normal) return;
    fill({x + Frames::Border, y, width - 2 * Frames::Border, height}, Colors::RowHover);
}

void PlayerNameRow::renderFace(Minecraft* minecraft, ControlState state) {
    constexpr int FaceX = 6, FaceY = 2, TextX = 23, TextY = 4;
    PlayerFace::draw(minecraft, x + FaceX, y + FaceY);
    Font* font = minecraft->font;
    const int color = isSelf && state == ControlState::Normal ? Colors::Dim : Colors::White;
    drawString(font, font->cutToWidth(name, (float)(width - TextX - FaceX)), x + TextX, y + TextY, color);
}
