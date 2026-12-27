#include "PlayRow.h"
#include "../../Font.h"
#include "../../components/rows/PlateSkin.h"
#include "../../style/Colors.h"
#include "../../../Minecraft.h"

constexpr int DetailSize = 24, DetailMargin = (PlayRow::Height - DetailSize) / 2;
constexpr int TextLeft = 38, TextMargin = 8;

PlayRow::PlayRow() : Button(0, Height), detail(Icons::Edit, DetailSize, DetailSize) {
    detail.visible = false;
}

void PlayRow::addDetail(const Icon& icon, const std::function<void()>& onClick) {
    detail.icon = icon;
    detail.onClick = onClick;
    detail.visible = true;
}

GuiControl* PlayRow::controlAt(int px, int py) {
    GuiControl* control = detail.controlAt(px, py);
    return control ? control : Button::controlAt(px, py);
}

bool PlayRow::owns(const GuiControl& control) const {
    return Button::owns(control) || detail.owns(control);
}

void PlayRow::setupPositions() {
    detail.x = x + width - DetailMargin - DetailSize;
    detail.y = y + DetailMargin;
}

void PlayRow::render(Minecraft* minecraft, int xm, int ym) {
    PlateSkin::draw(minecraft, getArea(), getState(xm, ym));
    Button::render(minecraft, xm, ym);
    detail.render(minecraft, xm, ym);
}

void PlayRow::drawLine(Font* font, int line, const std::string& left, int color, const std::string& right) {
    const int textY = y + 7 + 12 * line;
    const int end = detail.visible ? detail.x - TextMargin : x + width - TextMargin;
    const int rightX = end - font->width(right);
    if (!right.empty()) drawString(font, right, rightX, textY, Colors::Dim);
    const int space = (right.empty() ? end : rightX - TextMargin) - (x + TextLeft);
    drawString(font, font->cutToWidth(left, (float)space), x + TextLeft, textY, color);
}
