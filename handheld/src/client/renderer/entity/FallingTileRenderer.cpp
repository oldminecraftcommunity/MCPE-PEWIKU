#include "FallingTileRenderer.h"
#include "../LightGamma.h"
#include "../TileRenderer.h"
#include "../../../world/entity/item/FallingTile.h"
#include "../../../world/level/tile/Tile.h"
#include "../../../world/level/Level.h"
#include "../../../world/level/Region.h"

FallingTileRenderer::FallingTileRenderer() {
    this->shadowRadius = 0.5f;
    tileRenderer = new TileRenderer();
}

FallingTileRenderer::~FallingTileRenderer() {
    delete tileRenderer;
}

void FallingTileRenderer::render( Entity* e, float x, float y, float z, float rot, float a ) {
    FallingTile* tile = (FallingTile*) e;

    glPushMatrix();
    glTranslatef(x, y, z);

    bindTexture("terrain.png");
    Tile* tt = Tile::tiles[tile->tile];

    Level* level = tile->getLevel();

    if (tt != NULL) {
        const int xt = Mth::floor(tile->x), yt = Mth::floor(tile->y), zt = Mth::floor(tile->z);
        Region region(level, xt - 1, yt - 1, zt - 1, xt + 1, yt + 1, zt + 1);
        float brightnessRamp[16];
        LightGamma::apply(level->dimension->brightnessRamp, brightnessRamp);
        region.brightnessRamp = brightnessRamp;
        tileRenderer->renderBlock(tt, &region, xt, yt, zt);
    }
    glPopMatrix();
}
