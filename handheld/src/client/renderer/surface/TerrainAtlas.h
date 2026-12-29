#pragma once

#include <array>
#include <vector>

struct TextureData;

// terrain.png in the memory of the game: some of its pictures become grey, for the game to colour them, and free cells
// get pictures made from others
namespace TerrainAtlas {

constexpr const char* FileName = "terrain.png";
constexpr int Columns = 16;
constexpr int TileSize = 16;

constexpr int GrassSide = 3;
// Grey: what hangs over the side of the grass
constexpr int GrassFringe = 2 * 16 + 6;
constexpr int SnowyGrassSide = 4 * 16 + 4;

// Not in the file: the side of the grass without its green, and the snow of the snowy side alone
constexpr int BareGrassSide = 11 * 16 + 4;
constexpr int SnowFringe = 11 * 16 + 5;
// Without its scratches
constexpr int PlainIce = 14;

// The top of the water, then its sides, see WaterTexture and WaterSideTexture
constexpr int Water = 12 * 16 + 13;
constexpr std::array<int, 5> WaterTiles = {Water, Water + 1, Water + 2, Water + 17, Water + 18};
bool isWater(int tile);
// The sides of water and lava: one picture of four tiles, turned as it flows
bool isFlowing(int tile);

using Pixels = std::vector<unsigned char>;
// Red, green, blue and alpha of a tile in a whole picture
Pixels getTile(const unsigned char* pixels, int tile);
// Water without ripples
Pixels makeEvenWater();

// Does nothing to a picture of another shape
void prepare(TextureData& image);

} // namespace TerrainAtlas
