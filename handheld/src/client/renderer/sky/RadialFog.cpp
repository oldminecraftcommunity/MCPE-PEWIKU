#include "RadialFog.h"

#include <cmath>

#include "../../../util/Mth.h"

float RadialFog::getDensity(float distance) {
    return Mth::clamp((distance - Start) / (1 - Start), 0.0f, 1.0f);
}

void RadialFog::onGraphicsReset() {
    texture = 0;
}

#ifdef OPENGL_ES

bool RadialFog::begin(float radius, const SkyColors& colors, bool fadeAlpha) {
    glDisable2(GL_FOG);
    const Vec3 &haze = colors.getHazeAway(), &sunHaze = colors.getSunHaze();
    const GLfloat away[] = {haze.x, haze.y, haze.z}, atSun[] = {sunHaze.x, sunHaze.y, sunHaze.z};
    FixedFunction::beginRadialFog(radius * Start, radius, away, atSun, colors.getSunSide(), fadeAlpha);
    return true;
}

void RadialFog::end() {
    FixedFunction::endRadialFog();
}

#else

constexpr int MapSize = 128;
// The map reaches as many radiuses to every side. The corners of the visible world are farther than one
constexpr float MapReach = 2;

void RadialFog::updateTexture() {
    constexpr int Shades = 256;
    unsigned char shades[Shades][3];
    for (int i = 0; i < Shades; ++i) {
        const Vec3 color = colors.getHaze(i * 2.0f / (Shades - 1) - 1);
        const float channels[] = {color.x, color.y, color.z};
        for (int j = 0; j < 3; ++j)
            shades[i][j] = static_cast<unsigned char>(Mth::clamp(channels[j], 0.0f, 1.0f) * 255 + 0.5f);
    }

    const bool create = pixels.empty();
    if (create) pixels.resize(MapSize * MapSize * 4);
    unsigned char* pixel = pixels.data();
    for (int row = 0; row < MapSize; ++row) {
        for (int column = 0; column < MapSize; ++column, pixel += 4) {
            const float x = ((column + 0.5f) * 2 / MapSize - 1) * MapReach;
            const float z = ((row + 0.5f) * 2 / MapSize - 1) * MapReach;
            const float distance = std::sqrt(x * x + z * z);
            const unsigned char* shade = shades[static_cast<int>((x / distance + 1) / 2 * (Shades - 1) + 0.5f)];
            for (int i = 0; i < 3; ++i)
                pixel[i] = shade[i];
            if (create) pixel[3] = static_cast<unsigned char>(getDensity(distance) * 255 + 0.5f);
        }
    }
}

bool RadialFog::begin(float radius, const SkyColors& newColors, bool fadeAlpha) {
    if (!GLEW_VERSION_1_3) return false;
    glDisable2(GL_FOG);

    // After the light, see LightTexture
    glActiveTexture(GL_TEXTURE2);
    const bool create = texture == 0;
    if (create) {
        glGenTextures(1, &texture);
        glBindTexture(GL_TEXTURE_2D, texture);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
    } else {
        glBindTexture(GL_TEXTURE_2D, texture);
    }
    if (create || !colors.looksLike(newColors)) {
        colors = newColors;
        updateTexture();
        if (create)
            glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA8, MapSize, MapSize, 0, GL_RGBA, GL_UNSIGNED_BYTE, pixels.data());
        else
            glTexSubImage2D(GL_TEXTURE_2D, 0, 0, 0, MapSize, MapSize, GL_RGBA, GL_UNSIGNED_BYTE, pixels.data());
    }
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

void RadialFog::end() {
    glActiveTexture(GL_TEXTURE2);
    glDisable(GL_TEXTURE_GEN_S);
    glDisable(GL_TEXTURE_GEN_T);
    glDisable(GL_TEXTURE_2D);
    glActiveTexture(GL_TEXTURE0);
}

#endif
