#include "LavaSideTexture.h"

#include "../../../world/level/tile/Tile.h"

LavaSideTexture::LavaSideTexture() : super(Tile::lava->tex + 1), tickCount(0) {
    replicate = 2;
}

void LavaSideTexture::tick() {
    tickCount++;
    step();
    draw(tickCount / 3);
}
