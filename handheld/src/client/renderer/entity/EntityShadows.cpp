#include "EntityShadows.h"

#include <cmath>

#include "../Tesselator.h"
#include "../VertexArrays.h"
#include "../../../util/Mth.h"

// The volume that a shadow fills, from the feet down, in radii of the shadow
constexpr int NumSides = 13;
constexpr float TopRadius = 0.75f, BottomRadius = 0.25f, Depth = 3;
// Up to the surface of a layer of snow, which feet sink in
constexpr float AboveFeet = 0.16f;
constexpr int SoftRings = 12;
// The largest and the smallest ring of a soft shadow
constexpr float OuterRing = 1.65f, InnerRing = 0.4f;

// In parts of the size of the shadow. The rings lie so that their sum fades out smoothly at both ends.
static float getRingSize(int ring, int rings) {
    if (rings == 1) return 1;
    const float share = (ring + 0.5f) / rings;
    // The inverse of Mth::smoothStep
    return Mth::lerp(OuterRing, InnerRing, 0.5f - std::sin(std::asin(1 - 2 * share) / 3));
}

EntityShadows::EntityShadows() : bufferId(0), hasStencil(false) {}

void EntityShadows::onGraphicsReset() {
    bufferId = 0;
}

void EntityShadows::add(const Shadow& shadow) {
    if (shadow.radius > 0) shadows.push_back(shadow);
}

RenderChunk EntityShadows::buildVolumes(int rings) {
    Tesselator& t = Tesselator::instance;
    t.begin();
    const auto addVolume = [&](const Shadow& shadow, float size) {
        const float heights[3] = {AboveFeet, 0, -Depth * shadow.radius};
        const float radius = shadow.radius * size;
        const float radii[3] = {TopRadius * radius, TopRadius * radius, BottomRadius * radius};
        Vec3 circles[3][NumSides];
        for (int ring = 0; ring < 3; ++ring) {
            for (int i = 0; i < NumSides; ++i) {
                const float angle = i * 2 * Mth::PI / NumSides;
                circles[ring][i] =
                    shadow.feet + Vec3(Mth::cos(angle) * radii[ring], heights[ring], -Mth::sin(angle) * radii[ring]);
            }
        }

        auto quad = [&](const Vec3& a, const Vec3& b, const Vec3& c, const Vec3& d) {
            for (const Vec3* v : {&a, &b, &c, &d})
                t.vertex(v->x, v->y, v->z);
        };
        for (int ring = 0; ring < 2; ++ring) {
            const Vec3(&upper)[NumSides] = circles[ring];
            const Vec3(&lower)[NumSides] = circles[ring + 1];
            for (int i = 0; i < NumSides; ++i) {
                const int next = (i + 1) % NumSides;
                quad(upper[i], lower[i], lower[next], upper[next]);
            }
        }
        const Vec3(&top)[NumSides] = circles[0];
        const Vec3(&bottom)[NumSides] = circles[2];
        for (int i = 1; i + 1 < NumSides; i += 2) {
            const int last = (i + 2) % NumSides;
            quad(top[0], top[i], top[i + 1], top[last]);
            quad(bottom[last], bottom[i + 1], bottom[i], bottom[0]);
        }
    };
    for (const Shadow& shadow : shadows) {
        // Together the rings are as strong as the shadow
        t.color(shadow.color.x, shadow.color.y, shadow.color.z, 1 - std::pow(1 - shadow.alpha, 1.0f / rings));
        for (int ring = 0; ring < rings; ++ring)
            addVolume(shadow, getRingSize(ring, rings));
    }
    return t.end(true, bufferId);
}

void EntityShadows::render(bool isSoft) {
    if (shadows.empty()) return;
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

        draw(isSoft ? SoftRings : 1);

        glDepthMask(GL_TRUE);
        glDisable2(GL_STENCIL_TEST);
        glDisable2(GL_BLEND);
        glEnable2(GL_ALPHA_TEST);
        glEnable2(GL_TEXTURE_2D);
        glColor4f2(1, 1, 1, 1);
    }
    shadows.clear();
}

void EntityShadows::draw(int rings) {
    const RenderChunk volumes = buildVolumes(rings);
    const VertexArrays arrays(VertexArrays::Color);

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

    // Darken a pixel once for each of them. There are enough volumes over it on the screen: those that were counted
    glBlendFunc2(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    glStencilFunc(GL_NOTEQUAL, 0, 0xff);
    glStencilOp(GL_KEEP, GL_KEEP, rings == 1 ? GL_ZERO : GL_DECR);
    glDisable2(GL_DEPTH_TEST);
    glCullFace(GL_FRONT);
    arrays.draw(volumes);

    glCullFace(GL_BACK);
    glEnable2(GL_DEPTH_TEST);
}
