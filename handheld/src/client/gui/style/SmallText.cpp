#include "SmallText.h"
#include "Colors.h"
#include "../Font.h"
#include "../Gui.h"
#include "../../renderer/Tesselator.h"

static float getPixelSize() {
    return Gui::scale.toGui((float)Gui::scale.countTextPixels());
}

float SmallText::getWidth(Font& font, const std::string& text) {
    return font.width(text) * getPixelSize();
}

void SmallText::draw(Font& font, const std::string& text, float x, float y, int color) {
    const float size = getPixelSize();
    Tesselator& t = Tesselator::instance;
    t.scale2d(size, size);
    font.drawShadow(text, Gui::scale.align(x) / size, Gui::scale.align(y) / size, color);
    t.resetScale();
}

std::string SmallText::formatCount(int count) {
    return count > 99 ? "99+" : std::to_string(count);
}

void SmallText::drawCount(Font& font, int count, float x, float y, bool isAllowed) {
    if (count > 1) draw(font, formatCount(count), x, y, isAllowed ? Colors::Count : Colors::Missing);
}
