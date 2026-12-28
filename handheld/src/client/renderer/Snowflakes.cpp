#include "Snowflakes.h"

#include <cmath>

#include "CameraMatrix.h"
#include "Tesselator.h"
#include "gles.h"
#include "surface/ColdMap.h"
#include "surface/PlaceHash.h"
#include "../../util/Mth.h"
#include "../../world/level/Level.h"

namespace {

constexpr int Count = 420;
// They fill a box around the camera. Those that leave it on one side come back on the other
constexpr float Width = 30, Height = 20;
// How far they are seen
constexpr float Reach = 14;

float wrap(float place, float size) {
    return place - std::floor(place / size) * size - size / 2;
}

float getAlpha(float distance) {
    return 0.9f * Mth::smoothStep((Reach - distance) / 7) * Mth::smoothStep((distance - 1.5f) / 2.5f);
}

} // namespace

void Snowflakes::draw(
    Level& level, ColdMap& coldMap, const Vec3& camera, const CameraMatrix& view, float time, const Vec3& color
) {
    if (coldMap.get(Mth::floor(camera.x), Mth::floor(camera.y), Mth::floor(camera.z), 0.06f) == 0) return;

    glDisable2(GL_TEXTURE_2D);
    glEnable2(GL_BLEND);
    glBlendFunc2(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    glDisable2(GL_CULL_FACE);
    glDisable2(GL_ALPHA_TEST);
    glDepthMask(GL_FALSE);

    const float* m = view.data;
    const Vec3 right(m[0], m[4], m[8]), up(m[1], m[5], m[9]);
    Tesselator& t = Tesselator::instance;
    t.begin();
    for (int i = 0; i < Count; ++i) {
        const auto getHash = [i](int number) { return getPlaceHash(i, 0, 0, number); };
        const float sway = std::sin(time * 0.03f + i) * 0.5f;
        const Vec3 place(
            wrap(getHash(0) * Width + time * 0.012f + sway - camera.x, Width),
            wrap(getHash(1) * Height - time * (0.035f + 0.02f * getHash(2)) - camera.y, Height),
            wrap(getHash(3) * Width + sway - camera.z, Width)
        );
        const float alpha = getAlpha(place.length());
        if (alpha <= 0.02f) continue;
        const int x = Mth::floor(place.x + camera.x), y = Mth::floor(place.y + camera.y),
                  z = Mth::floor(place.z + camera.z);
        if (coldMap.get(x, y, z, 0.03f) < 0.5f || level.getHeightmap(x, z) > y) continue;

        const float size = 0.028f + 0.022f * getHash(4);
        const Vec3 toRight = right * size, toTop = up * size;
        t.color(color.x, color.y, color.z, alpha);
        for (const Vec3& corner :
             {place - toRight - toTop, place + toRight - toTop, place + toRight + toTop, place - toRight + toTop})
            t.vertex(corner.x, corner.y, corner.z);
    }
    t.draw();

    glDepthMask(GL_TRUE);
    glEnable2(GL_ALPHA_TEST);
    glEnable2(GL_CULL_FACE);
    glDisable2(GL_BLEND);
    glEnable2(GL_TEXTURE_2D);
    glColor4f2(1, 1, 1, 1);
}
