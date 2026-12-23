#include "EntityShadows.h"

#include "../Tesselator.h"
#include "../VertexArrays.h"
#include "../../../util/Mth.h"

// The volume that a shadow fills, from the feet down, in radii of the shadow
constexpr int NumSides = 13;
constexpr float TopRadius = 0.75f, BottomRadius = 0.25f, Depth = 3;
// Up to the surface of a layer of snow, which feet sink in
constexpr float AboveFeet = 0.16f;
// The shadow of a burning entity, in parts of the usual colour and strength
constexpr float FireRed = 4, FireGreen = 0.5f, FireBlue = 0.4f, FireAlpha = 0.6f;

EntityShadows::EntityShadows() : bufferId(0), hasStencil(false) {}

void EntityShadows::onGraphicsReset() {
    bufferId = 0;
}

void EntityShadows::add(const Vec3& feet, float radius, bool isBurning) {
    if (radius > 0) (isBurning ? burningShadows : shadows).push_back({feet, radius});
}

RenderChunk EntityShadows::buildVolumes(const Shadows& group) {
    Tesselator& t = Tesselator::instance;
    t.begin();
    for (const Shadow& shadow : group) {
        const float heights[3] = {AboveFeet, 0, -Depth * shadow.radius};
        const float radii[3] = {TopRadius * shadow.radius, TopRadius * shadow.radius, BottomRadius * shadow.radius};
        Vec3 rings[3][NumSides];
        for (int ring = 0; ring < 3; ++ring) {
            for (int i = 0; i < NumSides; ++i) {
                const float angle = i * 2 * Mth::PI / NumSides;
                rings[ring][i] =
                    shadow.feet + Vec3(Mth::cos(angle) * radii[ring], heights[ring], -Mth::sin(angle) * radii[ring]);
            }
        }

        auto quad = [&t](const Vec3& a, const Vec3& b, const Vec3& c, const Vec3& d) {
            for (const Vec3* v : {&a, &b, &c, &d})
                t.vertex(v->x, v->y, v->z);
        };
        for (int ring = 0; ring < 2; ++ring) {
            const Vec3(&upper)[NumSides] = rings[ring];
            const Vec3(&lower)[NumSides] = rings[ring + 1];
            for (int i = 0; i < NumSides; ++i) {
                const int next = (i + 1) % NumSides;
                quad(upper[i], lower[i], lower[next], upper[next]);
            }
        }
        const Vec3(&top)[NumSides] = rings[0];
        const Vec3(&bottom)[NumSides] = rings[2];
        for (int i = 1; i + 1 < NumSides; i += 2) {
            const int last = (i + 2) % NumSides;
            quad(top[0], top[i], top[i + 1], top[last]);
            quad(bottom[last], bottom[i + 1], bottom[i], bottom[0]);
        }
    }
    return t.end(true, bufferId);
}

void EntityShadows::render(const Vec3& color, float alpha) {
    if (shadows.empty() && burningShadows.empty()) return;
    if (bufferId == 0) {
        glGenBuffers2(1, &bufferId);
        GLint bits = 0;
        glGetIntegerv(GL_STENCIL_BITS, &bits);
        hasStencil = bits > 0;
    }
    if (hasStencil) {
        glDisable2(GL_TEXTURE_2D);
        glDisable2(GL_ALPHA_TEST);
        glEnable2(GL_BLEND);
        glEnable2(GL_CULL_FACE);
        glEnable2(GL_STENCIL_TEST);
        glDepthMask(GL_FALSE);

        // One colour at a time: a volume colours all the shadows that it covers on the screen
        glColor4f2(color.x, color.y, color.z, alpha);
        draw(shadows);
        glColor4f2(color.x * FireRed, color.y * FireGreen, color.z * FireBlue, alpha * FireAlpha);
        draw(burningShadows);

        glDepthMask(GL_TRUE);
        glDisable2(GL_STENCIL_TEST);
        glDisable2(GL_BLEND);
        glEnable2(GL_ALPHA_TEST);
        glEnable2(GL_TEXTURE_2D);
        glColor4f2(1, 1, 1, 1);
    }
    shadows.clear();
    burningShadows.clear();
}

void EntityShadows::draw(const Shadows& group) {
    if (group.empty()) return;
    const RenderChunk volumes = buildVolumes(group);
    const VertexArrays arrays;

    // Count for each pixel the volumes its surface is in: their back is hidden behind it and their front
    // is not. No colour yet.
    glBlendFunc2(GL_ZERO, GL_ONE);
    glStencilFunc(GL_ALWAYS, 0, 0xff);
    glCullFace(GL_FRONT);
    glStencilOp(GL_KEEP, GL_INCR, GL_KEEP);
    arrays.draw(volumes);
    glCullFace(GL_BACK);
    glStencilOp(GL_KEEP, GL_DECR, GL_KEEP);
    arrays.draw(volumes);

    // Darken these pixels once and zero the count
    glBlendFunc2(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    glStencilFunc(GL_NOTEQUAL, 0, 0xff);
    glStencilOp(GL_KEEP, GL_KEEP, GL_ZERO);
    glDisable2(GL_DEPTH_TEST);
    glCullFace(GL_FRONT);
    arrays.draw(volumes);

    glCullFace(GL_BACK);
    glEnable2(GL_DEPTH_TEST);
}
