#pragma once

#include <optional>
#include <vector>

#include "CloudPattern.h"
#include "SkyColors.h"
#include "../RenderChunk.h"
#include "../gles.h"

// Clouds of flat boxes, as in MCPE 0.11, in the pattern of the seed
class CloudRenderer
{
public:
    // The bottom of the clouds
    static constexpr float Height = 128.33f;
    // Blocks from the camera to the edge of the clouds, at any render distance
    static constexpr float Radius = 512;
    // Each is a cloud or none
    static constexpr int CellSize = 16;
    // Towards -x
    static constexpr float BlocksPerTick = 0.03f;

    ~CloudRenderer();

    void setSeed(int seed);
    // After setSeed. time: in ticks, moves the clouds
    void update(const Vec3& camera, double time, const SkyColors& colors);
    // With the matrix of the camera
    void draw() const;

    void onGraphicsReset() { buffer = 0; }

private:
    static constexpr int RadiusCells = static_cast<int>(Radius) / CellSize;
    // With the cell of the camera, and one more on every side for the neighbours
    static constexpr int Cells = 2 * RadiusCells + 3;

    bool hasCloud(int column, int row) const { return isFilled[row * Cells + column]; }
    void fillCells();
    void buildMesh(const SkyColors& colors);

    int seed = 0;
    std::optional<CloudPattern> pattern;
    // Of the pattern, in the middle
    long long cellX = 0, cellZ = 0;
    std::vector<char> isFilled;
    // At the corners of the cells
    std::vector<float> density;

    SkyColors colors;
    bool isMeshOld = true;
    GLuint buffer = 0;
    RenderChunk mesh;
    // From the camera
    Vec3 meshPlace;
};
