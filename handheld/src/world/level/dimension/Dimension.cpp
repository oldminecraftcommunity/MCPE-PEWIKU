#include "Dimension.h"
#include "NormalDayCycleDimension.h"

//#include "../levelgen/SimpleLevelSource.h"
#include "../levelgen/RandomLevelSource.h"
#include "../Level.h"
#include "../biome/BiomeSource.h"
#include "../chunk/ChunkSource.h"
#include "../tile/Tile.h"
#include "../../../util/Mth.h"

Dimension::Dimension() = default;

Dimension::~Dimension() {
    delete biomeSource;
}

void Dimension::init(Level* level) {
    this->level = level;
    init();
    updateLightRamp();
}

void Dimension::init() {
    biomeSource = new BiomeSource(level);
}

/*virtual*/
bool Dimension::isValidSpawn(int x, int z) {
    int topTile = level->getTopTile(x, z);

    if (topTile == Tile::invisible_bedrock->id) return false;

    //if (topTile != Tile::sand->id) return false;
    if (!Tile::tiles[topTile]->isSolidRender()) return false;

    return true;
}

float Dimension::getTimeOfDay(long time, float a) {
    return 1;
}

ChunkSource* Dimension::createRandomLevelSource() {
    return new RandomLevelSource(
        level, level->getSeed(), level->getLevelData()->getGeneratorVersion(),
        !level->isClientSide && level->getLevelData()->getSpawnMobs()
    );
    //return new PerformanceTestChunkSource(level);
}

void Dimension::updateLightRamp() {
    float ambientLight = 0.05f;
    for (int i = 0; i <= 15; /*Level::MAX_BRIGHTNESS;*/ i++) {
        float v = (1 - i / (float)(16 /*Level::MAX_BRIGHTNESS*/));
        // Boosted ambient lightning by ten times.
        brightnessRamp[i] = ((1 - v) / (v * 3 + 1)) * (1 - ambientLight) + ambientLight * 3;
    }
}

float* Dimension::getSunriseColor(float td, float a) {
    float span = 0.4f;
    float tt = Mth::cos(td * Mth::PI * 2) - 0.0f;
    float mid = -0.0f;
    if (tt >= mid - span && tt <= mid + span) {
        float aa = ((tt - mid) / span) * 0.5f + 0.5f;
        float mix = 1 - (((1 - Mth::sin(aa * Mth::PI))) * 0.99f);
        mix = mix * mix;
        sunriseCol[0] = (aa * 0.3f + 0.7f);
        sunriseCol[1] = (aa * aa * 0.7f + 0.2f);
        sunriseCol[2] = (aa * aa * 0.0f + 0.2f);
        sunriseCol[3] = mix;
        return sunriseCol;
    }
    return nullptr;
}

bool Dimension::mayRespawn() {
    return true;
}

Dimension* Dimension::getNew(int id) {
    if (id == NORMAL) return new Dimension();
    if (id == NORMAL_DAYCYCLE) return new NormalDayCycleDimension();
    return nullptr;
}

//
// DimensionFactory
//
Dimension* DimensionFactory::createDefaultDimension() {
    return Dimension::getNew(Dimension::NORMAL_DAYCYCLE);
}
