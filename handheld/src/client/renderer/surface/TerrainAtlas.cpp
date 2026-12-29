#include "TerrainAtlas.h"

#include <algorithm>

#include "../TextureData.h"

namespace {

using TerrainAtlas::Columns;
using TerrainAtlas::TileSize;
constexpr int Channels = 4;
constexpr int TilePixels = TileSize * TileSize;
// Between the ripples
constexpr int WaterLight = 214;

class Pictures
{
public:
    Pictures(unsigned char* pixels) : pixels(pixels) {}

    unsigned char* at(int tile, int pixel) const {
        const int x = tile % Columns * TileSize + pixel % TileSize, y = tile / Columns * TileSize + pixel / TileSize;
        return pixels + (y * Columns * TileSize + x) * Channels;
    }

private:
    unsigned char* pixels;
};

void copy(const unsigned char* from, unsigned char* to) {
    std::copy_n(from, Channels, to);
}

bool isOpaque(const unsigned char* pixel) {
    return pixel[3] >= 128;
}

// The colours of leaves come from their kind and place
void makeGrey(const Pictures& pictures, int tile, float light) {
    for (int i = 0; i < TilePixels; ++i) {
        unsigned char* pixel = pictures.at(tile, i);
        const float grey = (pixel[0] * 0.3f + pixel[1] * 0.59f + pixel[2] * 0.11f) * light;
        std::fill_n(pixel, 3, static_cast<unsigned char>((std::min)(grey, 255.0f)));
    }
}

} // namespace

bool TerrainAtlas::isWater(int tile) {
    return std::ranges::find(WaterTiles, tile) != WaterTiles.end();
}

bool TerrainAtlas::isFlowing(int tile) {
    return tile % Columns >= 14 && tile / Columns >= 12;
}

TerrainAtlas::Pixels TerrainAtlas::getTile(const unsigned char* pixels, int tile) {
    Pixels result(TilePixels * Channels);
    for (int y = 0; y < TileSize; ++y) {
        const int row = tile / Columns * TileSize + y, column = tile % Columns * TileSize;
        std::copy_n(
            pixels + (row * Columns * TileSize + column) * Channels, TileSize * Channels,
            &result[y * TileSize * Channels]
        );
    }
    return result;
}

TerrainAtlas::Pixels TerrainAtlas::makeEvenWater() {
    Pixels result(TilePixels * Channels, static_cast<unsigned char>(WaterLight));
    for (int i = 0; i < TilePixels; ++i)
        result[i * Channels + 3] = 255;
    return result;
}

void TerrainAtlas::prepare(TextureData& image) {
    if (!image.data || !image.transparent || image.w != Columns * TileSize || image.h != image.w) return;
    const Pictures pictures(image.data);

    constexpr int Dirt = 2;
    for (int i = 0; i < TilePixels; ++i) {
        const bool isFringe = isOpaque(pictures.at(GrassFringe, i));
        copy(pictures.at(isFringe ? Dirt : GrassSide, i), pictures.at(BareGrassSide, i));
        copy(pictures.at(SnowyGrassSide, i), pictures.at(SnowFringe, i));
        if (!isFringe) pictures.at(SnowFringe, i)[3] = 0;
    }

    constexpr int Ice = 4 * 16 + 3, PlainPixel = TileSize + 1;
    for (int i = 0; i < TilePixels; ++i)
        copy(pictures.at(Ice, PlainPixel), pictures.at(PlainIce, i));

    // As WaterTexture draws it
    for (int water : WaterTiles)
        for (int i = 0; i < TilePixels; ++i) {
            unsigned char* pixel = pictures.at(water, i);
            const int grey = (std::min)(WaterLight + (pixel[0] - 32) * 9 / 10, 255);
            std::fill_n(pixel, 3, static_cast<unsigned char>(grey));
            pixel[3] = 255;
        }

    // With and without holes, of all trees and of spruces
    for (int leaves : {3 * 16 + 4, 3 * 16 + 5, 8 * 16 + 4, 8 * 16 + 5})
        makeGrey(pictures, leaves, 1.6f);
}
