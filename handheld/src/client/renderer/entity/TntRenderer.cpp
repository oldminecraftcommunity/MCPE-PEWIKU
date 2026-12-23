#include "TntRenderer.h"
#include "EntityTint.h"
#include "../Tesselator.h"
#include "../../../world/level/tile/Tile.h"
#include "../../../world/entity/item/PrimedTnt.h"

TntRenderer::TntRenderer() {
    shadowScale = 0;
}

void TntRenderer::render(Entity* tnt_, float x, float y, float z, float rot, float a) {
    PrimedTnt* tnt = (PrimedTnt*)tnt_;
    glPushMatrix2();
    glTranslatef2((float)x, (float)y, (float)z);
    if (tnt->life - a + 1 < 10) {
        float g = 1 - ((tnt->life - a + 1) / 10.0f);
        if (g < 0) g = 0;
        if (g > 1) g = 1;
        g = g * g;
        g = g * g;
        float s = 1.0f + g * 0.3f;
        glScalef2(s, s, s);
    }

    bindTexture("terrain.png");

    Tesselator& t = Tesselator::instance;
    t.useNormals(true);
    tileRenderer.renderTile(Tile::tnt, 0);

    // The flashes grow brighter as the fuse burns down
    if (((tnt->life / 5) & 1) == 0) {
        const float flash = (1 - ((tnt->life - a + 1) / 100.0f)) * 0.8f;
        EntityTintPass pass({1, 1, 1, flash});
        tileRenderer.renderTile(Tile::tnt, 0);
    }
    t.useNormals(false);
    glPopMatrix2();
}
