#include "Icons.h"
#include "ButtonSkin.h"
#include "GuiColors.h"
#include "../Gui.h"
#include "../../Minecraft.h"
#include "../../renderer/Tesselator.h"
#include "../../renderer/Textures.h"

static void
drawRect(Minecraft* minecraft, const Sheet& sheet, const IntRectangle& rect, float x, float y, float scale) {
    const float texel = 1.0f / sheet.size;
    const float right = x + rect.w * scale, bottom = y + rect.h * scale;
    minecraft->textures->loadAndBindTexture(sheet.name);
    Tesselator& t = Tesselator::instance;
    t.begin();
    t.vertexUV(x, bottom, 0, rect.x * texel, rect.bottom() * texel);
    t.vertexUV(right, bottom, 0, rect.right() * texel, rect.bottom() * texel);
    t.vertexUV(right, y, 0, rect.right() * texel, rect.y * texel);
    t.vertexUV(x, y, 0, rect.x * texel, rect.y * texel);
    t.draw();
}

void Icons::draw(Minecraft* minecraft, const Icon& icon, float x, float y, int color) {
    glColor4f2(((color >> 16) & 0xff) / 255.0f, ((color >> 8) & 0xff) / 255.0f, (color & 0xff) / 255.0f, 1);
    drawRect(minecraft, icon.sheet, icon.rect, x, y, 1);
    glColor4f2(1, 1, 1, 1);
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
    const int color = state == ControlState::Normal ? GuiColors::White : ButtonSkin::getTextColor(state);
    // Each part of the colour is four times darker in a shadow, as in the one of a text
    if (icon.kind == Icon::White) draw(minecraft, icon, x + 1, y + 1, (color >> 2) & 0x3f3f3f);
    draw(minecraft, icon, x, y, color);
}
