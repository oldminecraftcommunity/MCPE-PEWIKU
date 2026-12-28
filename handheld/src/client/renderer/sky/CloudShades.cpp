#include "CloudShades.h"

#include <cmath>
#include <optional>

#include "CloudPattern.h"
#include "CloudRenderer.h"
#include "CloudShadeMap.h"
#include "../gles.h"

Vec3 CloudShades::place;
float CloudShades::strength = 0;
unsigned int CloudShades::texture = 0;
bool CloudShades::isTextureOld = true;

namespace {

struct Shades {
    int seed;
    // The corner of the map over the pattern
    long long x, z;
    CloudShadeMap map;
};
std::optional<Shades> shades;

} // namespace

void CloudShades::update(int seed, const Vec3& camera, double time, float daylight) {
    constexpr float FullStrength = 0.3f;
    // The map is made anew when the camera comes to another square of this size
    constexpr int Square = 256, Margin = (CloudShadeMap::Width - Square) / 2;
    const double shift = time * CloudRenderer::BlocksPerTick;
    const auto getCorner = [](double place) {
        return static_cast<long long>(std::floor(place / Square)) * Square - Margin;
    };
    const long long x = getCorner(camera.x + shift), z = getCorner(camera.z);
    if (!shades || shades->seed != seed || shades->x != x || shades->z != z) {
        shades.emplace(seed, x, z, CloudShadeMap(CloudPattern(seed), x, z));
        isTextureOld = true;
    }
    place = Vec3(static_cast<float>(shift - x), 0, static_cast<float>(-z));
    strength = FullStrength * daylight;
}

LightColors::Color CloudShades::shade(const LightColors::Color& light, float sky, const Vec3& at) {
    if (!isAnywhere()) return light;
    // As in ChunkShader
    const float openness = sky / (LightColors::Levels - 1);
    const float shade = strength * openness * openness * shades->map.get(at.x + place.x, at.z + place.z);
    return {light.r * (1 - shade), light.g * (1 - shade * 0.92f), light.b * (1 - shade * 0.7f)};
}

void CloudShades::bind() {
    if (texture == 0) {
        glGenTextures(1, &texture);
        glBindTexture2(GL_TEXTURE_2D, texture);
        glTexParameteri2(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
        glTexParameteri2(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
        glTexParameteri2(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
        glTexParameteri2(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
        isTextureOld = true;
    } else {
        glBindTexture2(GL_TEXTURE_2D, texture);
    }
    if (!isTextureOld) return;
    constexpr int Size = CloudShadeMap::Size;
    glTexImage2D2(
        GL_TEXTURE_2D, 0, GL_LUMINANCE, Size, Size, 0, GL_LUMINANCE, GL_UNSIGNED_BYTE, shades->map.getPixels().data()
    );
    isTextureOld = false;
}
