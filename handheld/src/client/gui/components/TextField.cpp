#include "TextField.h"
#include "../Font.h"
#include "../FontGlyphs.h"
#include "../style/Frames.h"
#include "../style/Icons.h"
#include "../style/Colors.h"
#include "../../Minecraft.h"
#include "../../../platform/time.h"
#include "../../../util/StringUtils.h"

constexpr int TextInset = 7, TextTop = 7;
constexpr int PadlockMargin = 14, EyeMargin = 18, EyeSpace = 22; // from the right edge
constexpr int DotStep = 6;

TextField::TextField(const std::string& text, int maxLength) : TextBox(text, maxLength), eye(EyeSpace, Height) {
    height = Height;
    eye.visible = false;
    eye.onClick = [this] { isShown = !isShown; };
}

void TextField::setSecret(bool showsLetters) {
    isSecret = eye.visible = true;
    isShown = showsLetters;
}

void TextField::wrap(Font& font, int maxLines) {
    // The cursor needs a place too
    lines = font.wrapWords(text + '_', (float)(width - 2 * TextInset));
    lines.back().pop_back();
    if ((int)lines.size() > maxLines) lines.erase(lines.begin(), lines.end() - maxLines);
    height = Height + ((int)lines.size() - 1) * font.lineHeight;
    if (lines.size() == 1) lines.clear();
}

GuiControl* TextField::controlAt(int px, int py) {
    GuiControl* control = eye.controlAt(px, py);
    return control ? control : TextBox::controlAt(px, py);
}

bool TextField::owns(const GuiControl& control) const {
    return TextBox::owns(control) || eye.owns(control);
}

void TextField::setupPositions() {
    eye.x = x + width - EyeSpace;
    eye.y = y;
}

void TextField::render(Minecraft* minecraft, int xm, int ym) {
    const ControlState state = getControlState(canFocus(), held && pointInside(xm, ym), selected && !focused);
    drawShaded(state == ControlState::Pressed ? 0.8f : 1.0f, state == ControlState::Hovered, [&] {
        Frames::draw(minecraft, NewFrames::Field, getArea());
    });

    const int left = x + TextInset, right = x + width, top = y + TextTop;
    int space = width - 2 * TextInset;
    if (isReadOnly()) {
        const int padlockX = right - PadlockMargin;
        Icons::drawWithShadow(minecraft, NewIcons::Lock, (float)padlockX, (float)top, Colors::Dim);
        space = padlockX - 4 - left;
    }
    if (isSecret) {
        Icons::drawEye(
            minecraft, (float)(right - EyeMargin), (float)top, isShown, eye.selected ? Colors::White : Colors::Soft
        );
        space = right - EyeSpace - left;
    }

    Font& font = *minecraft->font;
    if (text.empty() && !focused) {
        drawString(&font, font.cutToWidth(hint, (float)space), left, top, Colors::Dim);
        return;
    }
    if (focused) space -= font.width("_");
    const int end = isSecret && !isShown ? renderDots(minecraft, left, space)
                                         : renderText(font, left, space, isReadOnly() ? Colors::Soft : Colors::White);
    if (focused && getTimeMs() / 500 % 2 == 0)
        drawString(&font, "_", end, y + height - Height + TextTop, Colors::White);
}

int TextField::renderText(Font& font, int left, int space, int color) {
    if (!lines.empty()) {
        for (int i = 0; i < (int)lines.size(); ++i)
            drawString(&font, lines[i], left, y + TextTop + i * font.lineHeight, color);
        return left + font.width(lines.back());
    }
    // The end of a long line stays visible
    size_t start = 0;
    while (start < text.size() && font.width(text.substr(start)) > space)
        FontGlyphs::next(text, start);
    const std::string line = text.substr(start);
    drawString(&font, line, left, y + TextTop, color);
    return left + font.width(line);
}

int TextField::renderDots(Minecraft* minecraft, int left, int space) {
    const int length = (int)Util::utf8Length(text), fitting = space / DotStep;
    const int count = length < fitting ? length : fitting;
    for (int i = 0; i < count; ++i)
        Icons::drawWithShadow(
            minecraft, NewIcons::PasswordDot, (float)(left + DotStep * i), (float)(y + TextTop + 2), Colors::White
        );
    return left + DotStep * count + 1;
}
