#include "VertexRecorder.h"

#include <utility>

#include "client/Minecraft.h"
#include "client/renderer/EntityTileRenderer.h"
#include "client/renderer/Tesselator.h"

static std::vector<VertexRecorder::Vertex> recorded;

std::vector<VertexRecorder::Vertex> VertexRecorder::take() {
    return std::exchange(recorded, {});
}

// What TileRenderer needs of the client

bool Minecraft::useAmbientOcclusion = true;
EntityTileRenderer* EntityTileRenderer::instance = nullptr;
void EntityTileRenderer::render() {}

Tesselator Tesselator::instance(0);
Tesselator::Tesselator(int size) : size(size) {}
Tesselator::~Tesselator() {}

void Tesselator::begin() {}
void Tesselator::draw() {}
void Tesselator::color(float, float, float) {}
void Tesselator::color(float, float, float, float) {}
void Tesselator::color(int, int, int) {}
void Tesselator::shadedColor(int, float, float) {}
void Tesselator::light(const CellLight&, SkyPart) {}
void Tesselator::normal(float, float, float) {}
void Tesselator::offset(float, float, float) {}
void Tesselator::addOffset(float, float, float) {}

void Tesselator::vertexUV(float x, float y, float z, float u, float v) {
    recorded.push_back({x, y, z, u, v});
}
