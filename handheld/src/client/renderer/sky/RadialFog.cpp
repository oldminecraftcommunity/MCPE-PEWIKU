#include "RadialFog.h"

#include <algorithm>
#include <cmath>

#include "../../../util/Mth.h"

// At the surface and under it nothing would be left of the water
constexpr float MinHeight = 0.5f;

float RadialFog::getDensity(float distance) {
    return Mth::clamp((distance - Start) / (1 - Start), 0.0f, 1.0f);
}

float RadialFog::getMirrorShare(float distance, float height) {
    const float flatness = 1 - height / std::sqrt(height * height + distance * distance);
    return 0.8f * flatness * flatness * flatness * flatness * flatness;
}

#ifdef OPENGL_ES

void RadialFog::onGraphicsReset() {}

bool RadialFog::begin(float radius, const SkyColors& colors, bool fadeAlpha) {
    this->radius = radius;
    glDisable2(GL_FOG);
    const Vec3 &haze = colors.getHazeAway(), &sunHaze = colors.getSunHaze();
    const GLfloat away[] = {haze.x, haze.y, haze.z}, atSun[] = {sunHaze.x, sunHaze.y, sunHaze.z};
    FixedFunction::beginRadialFog(radius * Start, radius, away, atSun, colors.getSunSide(), fadeAlpha);
    return true;
}

void RadialFog::mirror(float height) {
    FixedFunction::setFogMirror((std::max)(height, MinHeight) / radius);
}

void RadialFog::end() {
    FixedFunction::endRadialFog();
}

#else

namespace {

constexpr int MapSize = 128;
// The map reaches as many radiuses to every side. The corners of the visible world are farther than one
constexpr float MapReach = 2;

// Of the pixels of a map from the camera, in shares of the radius
const std::vector<float>& getDistances() {
    static const std::vector<float> distances = [] {
        std::vector<float> result;
        for (int row = 0; row < MapSize; ++row)
            for (int column = 0; column < MapSize; ++column)
                result.push_back(
                    std::hypot((column + 0.5f) * 2 / MapSize - 1, (row + 0.5f) * 2 / MapSize - 1) * MapReach
                );
        return result;
    }();
    return distances;
}

unsigned char toByte(float share) {
    return static_cast<unsigned char>(Mth::clamp(share, 0.0f, 1.0f) * 255 + 0.5f);
}

} // namespace

void RadialFog::onGraphicsReset() {
    fog.texture = water.texture = 0;
}

void RadialFog::updateColors() {
    constexpr int Shades = 256;
    unsigned char shades[Shades][3];
    for (int i = 0; i < Shades; ++i) {
        const Vec3 color = colors.getHaze(i * 2.0f / (Shades - 1) - 1);
        shades[i][0] = toByte(color.x);
        shades[i][1] = toByte(color.y);
        shades[i][2] = toByte(color.z);
    }

    const std::vector<float>& distances = getDistances();
    fog.pixels.resize(distances.size() * 4);
    for (std::size_t i = 0; i < distances.size(); ++i) {
        const float x = ((i % MapSize + 0.5f) * 2 / MapSize - 1) * MapReach;
        const int shade = static_cast<int>((x / distances[i] + 1) / 2 * (Shades - 1) + 0.5f);
        std::copy_n(shades[shade], 3, &fog.pixels[i * 4]);
        fog.pixels[i * 4 + 3] = toByte(getDensity(distances[i]));
    }
}

void RadialFog::bind(Map& map, bool isChanged) {
    const bool create = map.texture == 0;
    if (create) glGenTextures(1, &map.texture);
    glBindTexture(GL_TEXTURE_2D, map.texture);
    if (create) {
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
        glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA8, MapSize, MapSize, 0, GL_RGBA, GL_UNSIGNED_BYTE, map.pixels.data());
    } else if (isChanged) {
        glTexSubImage2D(GL_TEXTURE_2D, 0, 0, 0, MapSize, MapSize, GL_RGBA, GL_UNSIGNED_BYTE, map.pixels.data());
    }
}

bool RadialFog::begin(float radius, const SkyColors& newColors, bool fadeAlpha) {
    if (!GLEW_VERSION_1_3) return false;
    this->radius = radius;
    glDisable2(GL_FOG);

    // After the light, see LightTexture
    glActiveTexture(GL_TEXTURE2);
    const bool isChanged = fog.pixels.empty() || !colors.looksLike(newColors);
    if (isChanged) {
        colors = newColors;
        updateColors();
        isWaterOld = true;
    }
    bind(fog, isChanged);
    glEnable(GL_TEXTURE_2D);

    // GL takes eye planes through the inverse of the current modelview: s and t follow the
    // camera-relative x and z that chunks, entities, particles and the clouds are drawn in
    const GLfloat scale = 0.5f / (radius * MapReach);
    const GLfloat planeS[4] = {scale, 0, 0, 0.5f};
    const GLfloat planeT[4] = {0, 0, scale, 0.5f};
    glTexGeni(GL_S, GL_TEXTURE_GEN_MODE, GL_EYE_LINEAR);
    glTexGenfv(GL_S, GL_EYE_PLANE, planeS);
    glTexGeni(GL_T, GL_TEXTURE_GEN_MODE, GL_EYE_LINEAR);
    glTexGenfv(GL_T, GL_EYE_PLANE, planeT);
    glEnable(GL_TEXTURE_GEN_S);
    glEnable(GL_TEXTURE_GEN_T);

    // rgb = map colour * density + previous * (1 - density)
    glTexEnvi(GL_TEXTURE_ENV, GL_TEXTURE_ENV_MODE, GL_COMBINE);
    glTexEnvi(GL_TEXTURE_ENV, GL_COMBINE_RGB, GL_INTERPOLATE);
    glTexEnvi(GL_TEXTURE_ENV, GL_SOURCE0_RGB, GL_TEXTURE);
    glTexEnvi(GL_TEXTURE_ENV, GL_OPERAND0_RGB, GL_SRC_COLOR);
    glTexEnvi(GL_TEXTURE_ENV, GL_SOURCE1_RGB, GL_PREVIOUS);
    glTexEnvi(GL_TEXTURE_ENV, GL_OPERAND1_RGB, GL_SRC_COLOR);
    glTexEnvi(GL_TEXTURE_ENV, GL_SOURCE2_RGB, GL_TEXTURE);
    glTexEnvi(GL_TEXTURE_ENV, GL_OPERAND2_RGB, GL_SRC_ALPHA);
    if (fadeAlpha) {
        // alpha = previous * (1 - density)
        glTexEnvi(GL_TEXTURE_ENV, GL_COMBINE_ALPHA, GL_MODULATE);
        glTexEnvi(GL_TEXTURE_ENV, GL_SOURCE0_ALPHA, GL_PREVIOUS);
        glTexEnvi(GL_TEXTURE_ENV, GL_OPERAND0_ALPHA, GL_SRC_ALPHA);
        glTexEnvi(GL_TEXTURE_ENV, GL_SOURCE1_ALPHA, GL_TEXTURE);
        glTexEnvi(GL_TEXTURE_ENV, GL_OPERAND1_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    } else {
        glTexEnvi(GL_TEXTURE_ENV, GL_COMBINE_ALPHA, GL_REPLACE);
        glTexEnvi(GL_TEXTURE_ENV, GL_SOURCE0_ALPHA, GL_PREVIOUS);
        glTexEnvi(GL_TEXTURE_ENV, GL_OPERAND0_ALPHA, GL_SRC_ALPHA);
    }

    glActiveTexture(GL_TEXTURE0);
    return true;
}

void RadialFog::mirror(float height) {
    height = (std::max)(height, MinHeight) / radius;
    // A small change of the height does not show
    if (std::fabs(height - waterHeight) > waterHeight * 0.02f) isWaterOld = true;
    if (isWaterOld) {
        waterHeight = height;
        const std::vector<float>& distances = getDistances();
        water.pixels = fog.pixels;
        for (std::size_t i = 0; i < distances.size(); ++i) {
            const float left = (1 - getDensity(distances[i])) * (1 - getMirrorShare(distances[i], height));
            water.pixels[i * 4 + 3] = toByte(1 - left);
        }
    }

    glActiveTexture(GL_TEXTURE2);
    bind(water, isWaterOld);
    isWaterOld = false;
    // alpha = density + previous * (1 - density): what mirrors hides the bottom
    const GLfloat white[4] = {1, 1, 1, 1};
    glTexEnvfv(GL_TEXTURE_ENV, GL_TEXTURE_ENV_COLOR, white);
    glTexEnvi(GL_TEXTURE_ENV, GL_COMBINE_ALPHA, GL_INTERPOLATE);
    glTexEnvi(GL_TEXTURE_ENV, GL_SOURCE0_ALPHA, GL_CONSTANT);
    glTexEnvi(GL_TEXTURE_ENV, GL_OPERAND0_ALPHA, GL_SRC_ALPHA);
    glTexEnvi(GL_TEXTURE_ENV, GL_SOURCE1_ALPHA, GL_PREVIOUS);
    glTexEnvi(GL_TEXTURE_ENV, GL_OPERAND1_ALPHA, GL_SRC_ALPHA);
    glTexEnvi(GL_TEXTURE_ENV, GL_SOURCE2_ALPHA, GL_TEXTURE);
    glTexEnvi(GL_TEXTURE_ENV, GL_OPERAND2_ALPHA, GL_SRC_ALPHA);
    glActiveTexture(GL_TEXTURE0);
}

void RadialFog::end() {
    glActiveTexture(GL_TEXTURE2);
    glDisable(GL_TEXTURE_GEN_S);
    glDisable(GL_TEXTURE_GEN_T);
    glDisable(GL_TEXTURE_2D);
    glActiveTexture(GL_TEXTURE0);
}

#endif
