#include "CornerButton.h"

#include "../style/Colors.h"
#include "../style/ControlState.h"
#include "../style/Frames.h"
#include "../style/Icons.h"
#include "../../renderer/gles.h"

void CornerButton::render(Minecraft* minecraft, const IntRectangle& place, const Icon& icon, bool isPressed) {
    constexpr float PlateOpacity = 0.65f;
    glEnable2(GL_BLEND);
    glBlendFunc2(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    glColor4f2(1, 1, 1, PlateOpacity);
    Frames::draw(minecraft, isPressed ? Frames::ButtonDown : Frames::Button, place);
    Icons::draw(minecraft, icon, place, isPressed ? ControlState::Pressed : ControlState::Normal);
}

void CornerButton::renderUnreadMark(const IntRectangle& chat) {
    const int x = chat.x + 11, y = chat.y + 4;
    fill(x, y, x + 5, y + 5, ControlColors::UnreadEdge);
    fill(x + 1, y + 1, x + 4, y + 4, ControlColors::Unread);
    glEnable2(GL_BLEND);
}
