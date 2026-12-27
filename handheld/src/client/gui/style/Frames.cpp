#include "Frames.h"
#include "../../Minecraft.h"
#include "../../renderer/Tesselator.h"
#include "../../renderer/Textures.h"

void Frames::draw(
    Minecraft* minecraft, const FrameSprite& sprite, float x, float y, float width, float height, Parts parts
) {
    const IntRectangle& rect = sprite.rect;
    const int border = sprite.border;
    const float texelU = 1.0f / sprite.sheet.width, texelV = 1.0f / sprite.sheet.height;
    const float xs[] = {x, x + border, x + width - border, x + width};
    const float ys[] = {y, y + border, y + height - border, y + height};
    const float us[] = {
        rect.x * texelU, (rect.x + border) * texelU, (rect.right() - border) * texelU, rect.right() * texelU
    };
    const float vs[] = {
        rect.y * texelV, (rect.y + border) * texelV, (rect.bottom() - border) * texelV, rect.bottom() * texelV
    };

    minecraft->textures->loadAndBindTexture(sprite.sheet.name);
    Tesselator& t = Tesselator::instance;
    t.begin();
    for (int row = 0; row < 3; ++row) {
        for (int column = 0; column < 3; ++column) {
            if (parts == Parts::WithoutMiddle && row == 1 && column == 1) continue;
            if (parts == Parts::WithoutRightSide && column == 2) continue;
            t.vertexUV(xs[column], ys[row + 1], 0, us[column], vs[row + 1]);
            t.vertexUV(xs[column + 1], ys[row + 1], 0, us[column + 1], vs[row + 1]);
            t.vertexUV(xs[column + 1], ys[row], 0, us[column + 1], vs[row]);
            t.vertexUV(xs[column], ys[row], 0, us[column], vs[row]);
        }
    }
    t.draw();
}

void Frames::draw(Minecraft* minecraft, const FrameSprite& sprite, const IntRectangle& area, Parts parts) {
    draw(minecraft, sprite, (float)area.x, (float)area.y, (float)area.w, (float)area.h, parts);
}
