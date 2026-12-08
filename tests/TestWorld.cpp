#include "TestWorld.h"

#include <cstddef>
#include <cstdint>
#include <cstdio>

#include "util/Mth.h"
#include "world/entity/MobCategory.h"
#include "world/item/Item.h"
#include "world/level/Level.h"
#include "world/level/LevelConstants.h"
#include "world/level/biome/Biome.h"
#include "world/level/chunk/LevelChunk.h"
#include "world/level/material/Material.h"
#include "world/level/storage/LevelData.h"
#include "world/level/tile/Tile.h"
#include "world/level/tile/entity/TileEntity.h"

namespace {

// FNV-1a, 64 bit.
class Hash {
public:
    void add(const void* data, std::size_t size) {
        const unsigned char* bytes = static_cast<const unsigned char*>(data);
        for (std::size_t i = 0; i < size; ++i) {
            value_ ^= bytes[i];
            value_ *= 1099511628211ull;
        }
    }

    std::string hex() const {
        char text[17];
        std::snprintf(text, sizeof(text), "%016llx", static_cast<unsigned long long>(value_));
        return text;
    }

private:
    std::uint64_t value_ = 14695981039346656037ull;
};

} // namespace

void initWorldStatics() {
    static bool done = false;
    if (done)
        return;
    done = true;

    Mth::initMth();
    Material::initMaterials();
    MobCategory::initMobCategories();
    Tile::initTiles();
    Item::initItems();
    Biome::initBiomes();
    TileEntity::initTileEntities();
}

void generateWorld(Level& level) {
    for (int x = 8; x < CHUNK_CACHE_WIDTH * CHUNK_WIDTH; x += CHUNK_WIDTH) {
        for (int z = 8; z < CHUNK_CACHE_WIDTH * CHUNK_DEPTH; z += CHUNK_DEPTH) {
            level.getTile(x, 64, z);
            while (level.updateLights()) {
            }
        }
    }
    level.setInitialSpawn();
}

std::string worldHashes(Level& level) {
    const LevelData* data = level.getLevelData();
    char line[64];
    std::snprintf(line, sizeof(line), "spawn %d %d %d\n", data->getXSpawn(), data->getYSpawn(), data->getZSpawn());
    std::string text = line;

    for (int x = 0; x < CHUNK_CACHE_WIDTH; ++x) {
        for (int z = 0; z < CHUNK_CACHE_WIDTH; ++z) {
            LevelChunk* chunk = level.getChunk(x, z);
            Hash blocks;
            blocks.add(chunk->getBlockData(), CHUNK_BLOCK_COUNT);
            blocks.add(chunk->data.data, chunk->data.length);
            Hash light;
            light.add(chunk->skyLight.data, chunk->skyLight.length);
            light.add(chunk->blockLight.data, chunk->blockLight.length);
            light.add(chunk->heightmap, sizeof(chunk->heightmap));

            text += std::to_string(x) + " " + std::to_string(z) + " " + blocks.hex() + " " + light.hex() + "\n";
        }
    }
    return text;
}
