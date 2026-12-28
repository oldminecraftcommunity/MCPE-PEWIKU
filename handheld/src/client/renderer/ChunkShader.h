#pragma once

// While it lives, the chunks are drawn with what the texture units of OpenGL 1 can't do: the light of HeldLight, which
// would have to be in their vertices, CloudShades and smooth edges of the pixels of the blocks.
class ChunkShader
{
public:
    // See GameRenderer::beginWorldFog
    enum class Fog {
        Radial,
        // RadialFog::mirror
        Mirror,
        // That of GL, under water and lava
        Exponential
    };

    ChunkShader();
    ~ChunkShader();
    ChunkShader(const ChunkShader&) = delete;
    ChunkShader& operator=(const ChunkShader&) = delete;

    static bool isSupported();
    // For the chunks that come next
    static void setFog(Fog fog) { ChunkShader::fog = fog; }
    // With linear filters of TerrainTexture: an edge is as wide as a pixel of the screen at any distance
    static void setSmoothPixels(bool isOn) { hasSmoothPixels = isOn; }

    static void onGraphicsReset();

private:
    static bool isNeeded();

    static Fog fog;
    static bool hasSmoothPixels;

    const bool isOn;
};
