#include "TerrainTexture.h"

#include <cstring>
#include <vector>

#include "TerrainAtlas.h"
#include "TileCopies.h"
#include "TileMargins.h"

namespace {

using TerrainAtlas::Columns;
using TerrainAtlas::TileSize;
using TileMargins::CellSize;
// Of a tile in the last copy, where a margin is one pixel
constexpr int LastSide = 2;

void setAnisotropy(float ratio) {
#ifdef OPENGL_ES
    constexpr GLenum Anisotropy = 0x84FE;
    const auto* extensions = reinterpret_cast<const char*>(glGetString(GL_EXTENSIONS));
    const bool isKnown = extensions && std::strstr(extensions, "GL_EXT_texture_filter_anisotropic");
#else
    constexpr GLenum Anisotropy = GL_TEXTURE_MAX_ANISOTROPY_EXT;
    const bool isKnown = GLEW_EXT_texture_filter_anisotropic;
#endif
    if (isKnown) glTexParameterf(GL_TEXTURE_2D, Anisotropy, ratio);
}

} // namespace

void TerrainTexture::make(const unsigned char* pixels) {
    clear();
    glGenTextures(1, &texture);
    glBindTexture(GL_TEXTURE_2D, texture);
    setFilters(false);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
#ifndef OPENGL_ES
    // As in the shader of FixedFunction
    glTexParameterf(GL_TEXTURE_2D, GL_TEXTURE_LOD_BIAS, -0.5f);
#endif
    setAnisotropy(8);

    int level = 0;
    for (int size = Columns * CellSize; size > 0; size /= 2)
        glTexImage2D(GL_TEXTURE_2D, level++, GL_RGBA, size, size, 0, GL_RGBA, GL_UNSIGNED_BYTE, nullptr);
    int lastLevel = 0;
    for (int side = TileSize; side > LastSide; side /= 2)
        ++lastLevel;
    // OpenGL ES 2 does not know this, there the copies after it are empty
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAX_LEVEL, lastLevel);

    for (int i = 0; i < Columns * Columns; ++i)
        updateTile(i, TerrainAtlas::getTile(pixels, i).data());
}

void TerrainTexture::bind(bool isSmooth) {
    glBindTexture(GL_TEXTURE_2D, texture);
    if (this->isSmooth != isSmooth) setFilters(isSmooth);
}

void TerrainTexture::setFilters(bool isSmooth) {
    this->isSmooth = isSmooth;
    glTexParameteri(
        GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, isSmooth ? GL_LINEAR_MIPMAP_LINEAR : GL_NEAREST_MIPMAP_LINEAR
    );
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, isSmooth ? GL_LINEAR : GL_NEAREST);
}

void TerrainTexture::updateTile(int tile, const unsigned char* pixels) {
    const bool isBlended = tile == TerrainAtlas::GrassFringe || tile == TerrainAtlas::SnowFringe;
    const std::vector<TileCopies::Pixels> copies = TileCopies::make(pixels, TileSize, isBlended);

    glBindTexture(GL_TEXTURE_2D, texture);
    for (int level = 0, side = TileSize; side >= LastSide; ++level, side /= 2) {
        const int size = side * CellSize / TileSize;
        const unsigned char* source = level == 0 ? pixels : copies[level - 1].data();
        glTexSubImage2D(
            GL_TEXTURE_2D, level, tile % Columns * size, tile / Columns * size, size, size, GL_RGBA, GL_UNSIGNED_BYTE,
            TileMargins::makeCell(tile, source, side).data()
        );
    }
}

void TerrainTexture::clear() {
    if (texture != 0) glDeleteTextures(1, &texture);
    texture = 0;
}
