#include "CloudRenderer.h"

#include <cmath>

#include "../Tesselator.h"
#include "../VertexArrays.h"
#include "../../../util/Mth.h"

constexpr float Thickness = 4;
constexpr float BlocksPerTick = 0.03f;

constexpr float LowestAlpha = 0.07f, HighestAlpha = 0.96f;

// Light of the sides
constexpr float TopLight = 1, NorthSouthLight = 0.95f, EastWestLight = 0.9f, BottomLight = 0.97f;

// Clouds nearer than this are lit by the sun more evenly
constexpr float GlowDistance = 120;

CloudRenderer::~CloudRenderer() {
    if (buffer) glDeleteBuffers(1, &buffer);
}

void CloudRenderer::setSeed(int newSeed) {
    if (pattern && seed == newSeed) return;
    seed = newSeed;
    pattern.emplace(seed);
    isFilled.clear();
}

void CloudRenderer::fillCells() {
    isFilled.resize(Cells * Cells);
    density.resize((Cells + 1) * (Cells + 1));
    const auto getPlace = [](long long cell, int index) {
        return static_cast<float>((cell + index - RadiusCells - 1) * CellSize);
    };
    constexpr float Middle = CellSize / 2.0f;
    for (int row = 0; row < Cells; ++row)
        for (int column = 0; column < Cells; ++column)
            isFilled[row * Cells + column] =
                pattern->hasCloud(getPlace(cellX, column) + Middle, getPlace(cellZ, row) + Middle);
    for (int row = 0; row <= Cells; ++row)
        for (int column = 0; column <= Cells; ++column)
            density[row * (Cells + 1) + column] = pattern->getDensity(getPlace(cellX, column), getPlace(cellZ, row));
}

void CloudRenderer::update(const Vec3& camera, double time, const SkyColors& newColors) {
    // The place of the camera over the pattern
    const double x = camera.x + time * BlocksPerTick, z = camera.z;
    const auto newCellX = static_cast<long long>(std::floor(x / CellSize));
    const auto newCellZ = static_cast<long long>(std::floor(z / CellSize));
    if (isFilled.empty() || cellX != newCellX || cellZ != newCellZ) {
        cellX = newCellX;
        cellZ = newCellZ;
        fillCells();
        isMeshOld = true;
    }
    if (!buffer) {
        glGenBuffers2(1, &buffer);
        isMeshOld = true;
    }
    if (isMeshOld || !colors.hasCloudsLike(newColors)) {
        buildMesh(newColors);
        colors = newColors;
        isMeshOld = false;
    }
    meshPlace =
        Vec3(static_cast<float>(cellX * CellSize - x), Height - camera.y, static_cast<float>(cellZ * CellSize - z));
}

void CloudRenderer::draw() const {
    if (mesh.vertexCount == 0) return;
    glPushMatrix2();
    glTranslatef2(meshPlace.x, meshPlace.y, meshPlace.z);
    VertexArrays(VertexArrays::Color).draw(mesh);
    glPopMatrix2();
}

// Around the corner of the camera's cell
void CloudRenderer::buildMesh(const SkyColors& newColors) {
    struct Corner {
        Vec3 color;
        float alpha;
    };
    constexpr int Corners = Cells + 1;
    std::vector<Corner> corners(Corners * Corners);
    const auto getPlace = [](int index) { return static_cast<float>((index - RadiusCells - 1) * CellSize); };
    for (int row = 0; row < Corners; ++row) {
        for (int column = 0; column < Corners; ++column) {
            const float x = getPlace(column), z = getPlace(row);
            const float east = x / std::sqrt(x * x + z * z + GlowDistance * GlowDistance);
            const int index = row * Corners + column;
            corners[index] = {newColors.getCloud(east), Mth::lerp(LowestAlpha, HighestAlpha, density[index])};
        }
    }

    Tesselator& t = Tesselator::instance;
    const auto addVertex = [&](int column, int row, float y, float light) {
        const auto& [color, alpha] = corners[row * Corners + column];
        t.color(color.x * light, color.y * light, color.z * light, alpha);
        t.vertex(getPlace(column), y, getPlace(row));
    };
    // A wall between two corners
    const auto addSide = [&](int column0, int row0, int column1, int row1, float light) {
        addVertex(column0, row0, 0, light);
        addVertex(column1, row1, 0, light);
        addVertex(column1, row1, Thickness, light);
        addVertex(column0, row0, Thickness, light);
    };

    t.begin();
    for (int row = 1; row < Cells - 1; ++row) {
        for (int column = 1; column < Cells - 1; ++column) {
            if (!hasCloud(column, row)) continue;
            const int right = column + 1, back = row + 1;

            addVertex(column, row, 0, BottomLight);
            addVertex(right, row, 0, BottomLight);
            addVertex(right, back, 0, BottomLight);
            addVertex(column, back, 0, BottomLight);

            addVertex(column, back, Thickness, TopLight);
            addVertex(right, back, Thickness, TopLight);
            addVertex(right, row, Thickness, TopLight);
            addVertex(column, row, Thickness, TopLight);

            if (!hasCloud(column, row - 1)) addSide(right, row, column, row, NorthSouthLight);
            if (!hasCloud(column, row + 1)) addSide(column, back, right, back, NorthSouthLight);
            if (!hasCloud(column - 1, row)) addSide(column, row, column, back, EastWestLight);
            if (!hasCloud(column + 1, row)) addSide(right, back, right, row, EastWestLight);
        }
    }
    mesh = t.end(true, buffer);
}
