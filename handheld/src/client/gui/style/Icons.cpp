#include "Icons.h"
#include "ButtonSkin.h"
#include "Colors.h"
#include "../Gui.h"
#include "../../Minecraft.h"
#include "../../renderer/Tesselator.h"
#include "../../renderer/Textures.h"

static void
drawRect(Minecraft* minecraft, const Sheet& sheet, const IntRectangle& rect, float x, float y, float scale) {
    const float texelU = 1.0f / sheet.width, texelV = 1.0f / sheet.height;
    const float right = x + rect.w * scale, bottom = y + rect.h * scale;
    minecraft->textures->loadAndBindTexture(sheet.name);
    Tesselator& t = Tesselator::instance;
    t.begin();
    t.vertexUV(x, bottom, 0, rect.x * texelU, rect.bottom() * texelV);
    t.vertexUV(right, bottom, 0, rect.right() * texelU, rect.bottom() * texelV);
    t.vertexUV(right, y, 0, rect.right() * texelU, rect.y * texelV);
    t.vertexUV(x, y, 0, rect.x * texelU, rect.y * texelV);
    t.draw();
}

void Icons::draw(Minecraft* minecraft, const Icon& icon, float x, float y, int color, float scale) {
    const auto part = [color](int shift) { return ((color >> shift) & 0xff) / 255.0f; };
    glColor4f2(part(16), part(8), part(0), part(24));
    drawRect(minecraft, icon.sheet, icon.rect, x, y, scale);
    glColor4f2(1, 1, 1, 1);
}

void Icons::drawWithShadow(Minecraft* minecraft, const Icon& icon, float x, float y, int color, float scale) {
    // Each part of the colour is four times darker in a shadow, as in the one of a text
    draw(minecraft, icon, x + scale, y + scale, (color & 0xff000000) | ((color >> 2) & 0x3f3f3f), scale);
    draw(minecraft, icon, x, y, color, scale);
}

void Icons::drawEye(Minecraft* minecraft, float x, float y, bool isOpen, int color) {
    drawWithShadow(minecraft, isOpen ? Icons::Eye : Icons::EyeClosed, x, y, isOpen ? color : Colors::Dim);
    if (!isOpen) draw(minecraft, Icons::EyeLine, x + 1, y - 1, color);
}

void Icons::drawPart(Minecraft* minecraft, const Icon& icon, float x, float y, const IntRectangle& part) {
    const IntRectangle rect(icon.rect.x + part.x, icon.rect.y + part.y, part.w, part.h);
    drawRect(minecraft, icon.sheet, rect, x + part.x, y + part.y, 1);
}

void Icons::draw(Minecraft* minecraft, const Icon& icon, const IntRectangle& control, ControlState state, float scale) {
    // The middle of the figure can be between two pixels of the interface
    const int shadow = icon.kind == Icon::Shaded ? 1 : 0;
    const float x = Gui::scale.align(control.x + (control.w - (icon.rect.w - shadow) * scale) / 2);
    const float y =
        Gui::scale.align(control.y + (control.h - (icon.rect.h - shadow) * scale) / 2) + (isDown(state) ? 1 : 0);
    if (icon.kind == Icon::Colored) {
        drawInState(state, [&] { drawRect(minecraft, icon.sheet, icon.rect, x, y, scale); });
        return;
    }
    const int color = state == ControlState::Normal ? Colors::White : ButtonSkin::getTextColor(state);
    if (icon.kind == Icon::White)
        drawWithShadow(minecraft, icon, x, y, color, scale);
    else
        draw(minecraft, icon, x, y, color, scale);
}
