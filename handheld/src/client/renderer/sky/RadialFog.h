#pragma once

#include <vector>

#include "SkyColors.h"
#include "../gles.h"

// Fog by horizontal distance from the camera, not by depth as GL fog, in the colours of the haze of the sky.
// OpenGL ES counts it in the shader, see FixedFunction. On the desktop texture unit 2 holds a map of the fog
// around the camera, texgen puts the camera-relative x and z onto it, and the combiner mixes it in.
class RadialFog
{
public:
    // Share of the radius where the fog begins
    static constexpr float Start = 0.3f;

    // At a distance in shares of the radius
    static float getDensity(float distance);

    // Takes the place of GL fog. Call with the camera's matrix as the modelview. With fadeAlpha, alpha goes to
    // zero by the density too. Returns false where it can't be done
    bool begin(float radius, const SkyColors& colors, bool fadeAlpha);
    // Between begin and end, for water that comes next: the flatter it is seen, the more of the haze it mirrors.
    // height: of the camera over the water
    void mirror(float height);
    void end();

    void onGraphicsReset();

private:
    // Share of the haze in water at a distance. Both are in shares of the radius
    static float getMirrorShare(float distance, float height);

    float radius = 1;

#ifndef OPENGL_ES
    // Red, green, blue and density around the camera
    struct Map {
        GLuint texture = 0;
        std::vector<unsigned char> pixels;
    };

    void updateColors();
    void bind(Map& map, bool isChanged);

    SkyColors colors;
    Map fog, water;
    float waterHeight = 0;
    bool isWaterOld = true;
#endif
};
