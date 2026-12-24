#include "SkyRenderer.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <iterator>
#include <vector>

#include "RadialFog.h"
#include "../Tesselator.h"
#include "../Textures.h"
#include "../VertexArrays.h"
#include "../../../util/Mth.h"
#include "../../../util/Random.h"

// The sky is a plane over the camera with a wall down from its edges
constexpr float SkyHeight = 16;
constexpr float SkyRadius = 512;
// Where the colours are counted, in degrees over the horizon. The edges of the haze are added to them
constexpr float Angles[] = {80, 65, 52, 42, 34, 28, 23, 19, 16, 13, 10.5f, 8.5f, 6.5f, 5, 3.5f, 2.5f};

constexpr float BodyDistance = 120;
constexpr float SunSize = 30, MoonSize = 20;
constexpr float SunGrowth = 0.35f;
// The glare from which the sun not only grows but shines brighter too
constexpr float ShineStart = 0.2f;
constexpr int MoonColumns = 4, MoonRows = 2;

constexpr int Sectors = 48;

namespace {
struct Bearing {
    float x, z;
};
} // namespace

static const std::array<Bearing, Sectors + 1>& getBearings() {
    static const auto bearings = [] {
        std::array<Bearing, Sectors + 1> result;
        for (int i = 0; i <= Sectors; ++i) {
            const float angle = Mth::TWO_PI * (i % Sectors) / Sectors;
            result[i] = {std::cos(angle), std::sin(angle)};
        }
        return result;
    }();
    return bearings;
}

SkyRenderer::~SkyRenderer() {
    if (buffers[0]) glDeleteBuffers(3, buffers);
}

void SkyRenderer::onGraphicsReset() {
    buffers[0] = 0;
}

void SkyRenderer::createBuffers() {
    glGenBuffers2(3, buffers);
    hazeRadius = 0;
    buildStars();
}

void SkyRenderer::renderColors(const SkyColors& newColors, float newHazeRadius) {
    if (!buffers[0]) createBuffers();
    if (hazeRadius != newHazeRadius || !colors.looksLike(newColors)) {
        colors = newColors;
        hazeRadius = newHazeRadius;
        buildColors();
        buildVeil();
    }

    glDisable2(GL_TEXTURE_2D);
    VertexArrays(VertexArrays::Color).draw(dome);
    glEnable2(GL_TEXTURE_2D);
}

// The same place of two rings and of two bearings next to each other make a quad
template <class Vertex> static void addRings(int rings, const Vertex& addVertex) {
    const auto& bearings = getBearings();
    for (int ring = 1; ring < rings; ++ring) {
        for (int i = 0; i < Sectors; ++i) {
            addVertex(ring - 1, bearings[i]);
            addVertex(ring, bearings[i]);
            addVertex(ring, bearings[i + 1]);
            addVertex(ring - 1, bearings[i + 1]);
        }
    }
}

static void setColor(const Vec3& color, float alpha = 1) {
    Tesselator::instance.color(color.x, color.y, color.z, alpha);
}

void SkyRenderer::buildColors() {
    struct Ring {
        float radius, y;
    };
    std::vector<Ring> rings = {{0, SkyHeight}, {SkyRadius, SkyHeight}};
    for (const float angle : Angles)
        rings.push_back({SkyHeight / std::tan(angle * Mth::DEGRAD), SkyHeight});
    rings.push_back({hazeRadius * RadialFog::Start, SkyHeight});
    rings.push_back({hazeRadius, SkyHeight});
    std::sort(rings.begin(), rings.end(), [](const Ring& a, const Ring& b) { return a.radius < b.radius; });
    rings.push_back({SkyRadius, -SkyRadius});
    rings.push_back({0, -SkyRadius});

    Tesselator& t = Tesselator::instance;
    t.begin();
    addRings(static_cast<int>(rings.size()), [&](int index, const Bearing& bearing) {
        const auto [radius, y] = rings[index];
        // The colour of the middle is the same on all sides
        const float east = radius > 0 ? bearing.x : 0;
        if (y < 0)
            setColor(colors.getHaze(east));
        else
            setColor(colors.getSky(east, y / std::hypot(radius, y), RadialFog::getDensity(radius / hazeRadius)));
        t.vertex(bearing.x * radius, y, bearing.z * radius);
    });
    dome = t.end(true, buffers[0]);
}

void SkyRenderer::buildVeil() {
    struct Ring {
        float radius, y, alpha;
    };
    constexpr Ring Rings[] = {{100, 7, 0}, {100, -5, 1}, {100, -100, 1}, {0, -100, 1}};

    Tesselator& t = Tesselator::instance;
    t.begin();
    addRings(static_cast<int>(std::size(Rings)), [&](int index, const Bearing& bearing) {
        const auto& [radius, y, alpha] = Rings[index];
        setColor(colors.getHaze(radius > 0 ? bearing.x : 0), alpha);
        t.vertex(bearing.x * radius, y, bearing.z * radius);
    });
    veil = t.end(true, buffers[1]);
}

// The stars of MCPE 0.11: small squares on a sphere
void SkyRenderer::buildStars() {
    constexpr int Tries = 1500;
    constexpr float Distance = 100;

    Random random(10842);
    Tesselator& t = Tesselator::instance;
    t.begin();
    for (int i = 0; i < Tries; ++i) {
        float x = random.nextFloat() * 2 - 1;
        float y = random.nextFloat() * 2 - 1;
        float z = random.nextFloat() * 2 - 1;
        const float size = 0.15f + random.nextFloat() * 0.1f;
        const float square = x * x + y * y + z * z;
        if (square >= 1 || square <= 0.01f) continue;

        const float length = std::sqrt(square);
        x /= length;
        y /= length;
        z /= length;
        const float yRot = std::atan2(x, z), xRot = std::atan2(std::hypot(x, z), y);
        const float zRot = random.nextFloat() * Mth::TWO_PI;
        const float ySin = std::sin(yRot), yCos = std::cos(yRot);
        const float xSin = std::sin(xRot), xCos = std::cos(xRot);
        const float zSin = std::sin(zRot), zCos = std::cos(zRot);
        for (int corner = 0; corner < 4; ++corner) {
            const float a = ((corner & 2) - 1) * size, b = (((corner + 1) & 2) - 1) * size;
            const float up = a * zCos - b * zSin, side = b * zCos + a * zSin;
            const float forward = -up * xCos;
            t.vertex(
                x * Distance + forward * ySin - side * yCos, y * Distance + up * xSin,
                z * Distance + side * ySin + forward * yCos
            );
        }
    }
    stars = t.end(true, buffers[2]);
}

void SkyRenderer::renderBodies(const Bodies& bodies) {
    const float angle = bodies.sunAngle * Mth::RADDEG;

    glDisable2(GL_CULL_FACE);
    glEnable2(GL_BLEND);
    glBlendFunc2(GL_ONE, GL_ONE);

    // They go from east to west
    glPushMatrix2();
    glRotatef2(-90, 0, 1, 0);
    glRotatef2(angle, 1, 0, 0);
    renderSun(bodies.sunGlare);
    glPushMatrix2();
    glRotatef2(180, 1, 0, 0);
    renderMoon(bodies.moonPhase);
    glPopMatrix2();

    glDisable2(GL_TEXTURE_2D);
    if (bodies.starBrightness > 0) {
        glBlendFunc2(GL_ONE_MINUS_DST_COLOR, GL_ONE);
        glColor4f2(bodies.starBrightness, bodies.starBrightness, bodies.starBrightness, 1);
        VertexArrays().draw(stars);
    }
    glPopMatrix2();

    glBlendFunc2(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    VertexArrays(VertexArrays::Color).draw(veil);

    glEnable2(GL_TEXTURE_2D);
    glDisable2(GL_BLEND);
    glEnable2(GL_CULL_FACE);
}

static void addBody(float size, float u0, float v0, float u1, float v1) {
    Tesselator& t = Tesselator::instance;
    t.vertexUV(-size, BodyDistance, -size, u1, v0);
    t.vertexUV(size, BodyDistance, -size, u0, v0);
    t.vertexUV(size, BodyDistance, size, u0, v1);
    t.vertexUV(-size, BodyDistance, size, u1, v1);
}

void SkyRenderer::renderSun(float glare) {
    textures->loadAndBindTexture("environment/sun.png");
    const float size = SunSize * (1 + SunGrowth * glare);
    Tesselator& t = Tesselator::instance;
    t.begin();
    t.color(1.0f, 1.0f, 1.0f);
    addBody(size, 0, 0, 1, 1);
    const float shine = (glare - ShineStart) / (1 - ShineStart);
    if (shine > 0) {
        t.color(shine, shine, shine);
        for (int i = 0; i < 2; ++i)
            addBody(size, 0, 0, 1, 1);
    }
    t.draw();
}

void SkyRenderer::renderMoon(int phase) {
    textures->loadAndBindTexture("environment/moon_phases.png");
    const int column = phase % MoonColumns, row = phase / MoonColumns % MoonRows;
    Tesselator& t = Tesselator::instance;
    t.begin();
    t.color(1.0f, 1.0f, 1.0f);
    addBody(
        MoonSize, column / (float)MoonColumns, row / (float)MoonRows, (column + 1) / (float)MoonColumns,
        (row + 1) / (float)MoonRows
    );
    t.draw();
}
