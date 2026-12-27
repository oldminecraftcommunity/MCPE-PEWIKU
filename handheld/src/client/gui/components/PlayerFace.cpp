#include "PlayerFace.h"
#include "../../Minecraft.h"
#include "../../renderer/Tesselator.h"
#include "../../renderer/Textures.h"
#include "../../renderer/gles.h"

void PlayerFace::draw(Minecraft* minecraft, int x, int y, int size, float opacity) {
    // The front of the head on a skin of 64x32
    constexpr float U0 = 8 / 64.0f, U1 = 16 / 64.0f, V0 = 8 / 32.0f, V1 = 16 / 32.0f;
    minecraft->textures->loadAndBindTexture("mob/char.png");
    glColor4f2(1, 1, 1, opacity);
    const float left = (float)x, right = left + size, top = (float)y, bottom = top + size;
    Tesselator& t = Tesselator::instance;
    t.begin();
    t.vertexUV(left, bottom, 0, U0, V1);
    t.vertexUV(right, bottom, 0, U1, V1);
    t.vertexUV(right, top, 0, U1, V0);
    t.vertexUV(left, top, 0, U0, V0);
    t.draw();
    glColor4f2(1, 1, 1, 1);
}
