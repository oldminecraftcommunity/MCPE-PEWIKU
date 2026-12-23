#include "VegetableTile.h"

VegetableTile::VegetableTile(int id, int tex, Item** vegetable) : super(id, tex), vegetable(vegetable) {}

Item* VegetableTile::getBaseSeed() {
    return *vegetable;
}

Item* VegetableTile::getBasePlant() {
    return *vegetable;
}

// Stages 0 to 7 show as 0, 0, 1, 1, 2, 2, 2, 3: the last one only when ripe
int VegetableTile::getStageTexture(int data) {
    if (data >= RipeData) return tex + 3;
    if (data == RipeData - 1) return tex + 2;
    return tex + data / 2;
}
