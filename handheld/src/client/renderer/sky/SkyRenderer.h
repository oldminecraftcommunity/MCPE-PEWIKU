#pragma once

#include "SkyColors.h"
#include "../RenderChunk.h"
#include "../gles.h"

class Textures;

// Draws the sky around the camera: its colours, the sun, the moon and the stars
class SkyRenderer
{
public:
    explicit SkyRenderer(Textures* textures) : textures(textures) {}
    ~SkyRenderer();

    // hazeRadius: how far the haze is full on the plane of the sky. Takes the matrix of the camera
    void renderColors(const SkyColors& colors, float hazeRadius);

    struct Bodies {
        float sunAngle; // in radians, 0 at noon
        float sunGlare; // from 0 to 1, when the player looks into the sun
        int moonPhase;
        float starBrightness;
    };
    // After the colours
    void renderBodies(const Bodies& bodies);

    void onGraphicsReset();

private:
    void createBuffers();
    void buildColors();
    void buildVeil();
    void buildStars();
    void renderSun(float glare);
    void renderMoon(int phase);

    Textures* textures;

    SkyColors colors;
    float hazeRadius = 0;

    GLuint buffers[3] = {};
    RenderChunk dome;
    // The haze again, over whatever goes down behind the horizon
    RenderChunk veil;
    RenderChunk stars;
};
