#include "TallGrass.h"
#include "../../entity/player/Player.h"
#include "../../item/Item.h"
#include "../../item/ShearsItem.h"
#include "../GrassColor.h"

TallGrass::TallGrass(int id, int tex) : super(id, tex, Material::replaceable_plant) {
    float ss = 0.4f;
    setShape(0.5f - ss, 0, 0.5f - ss, 0.5f + ss, 0.8f, 0.5f + ss);
}

int TallGrass::getTexture(int face, int data) {
    if (data == TALL_GRASS) return tex;
    if (data == FERN) return tex + 16 + 1;
    if (data == DEAD_SHRUB) return tex + 16;
    return tex;
}

int TallGrass::getColor() {
    return GrassColor::Default;
}

int TallGrass::getColor(int auxData) {
    if (auxData == DEAD_SHRUB) return 0xffffffff;
    return getColor();
}

int TallGrass::getColor(LevelSource* level, int x, int y, int z) {
    int d = level->getData(x, y, z);
    if (d == DEAD_SHRUB) return 0xffffff;

    return GrassColor::vary(getColor(), x, z);
}

int TallGrass::getResource(int data, Random* random) {
    if (random->nextInt(8) == 0) {
        return Item::seeds_wheat->id;
    }
    return -1;
}

void TallGrass::playerDestroy(Level* level, Player* player, int x, int y, int z, int data) {
    if (!level->isClientSide && player->getSelectedItem() != nullptr &&
        player->getSelectedItem()->id == Item::shears->id) {
        //player->awardStat(Stats.blockMined[id], 1);

        // drop leaf block instead of sapling
        ItemInstance itemInstance(Tile::tallgrass, 1, data);
        popResource(level, x, y, z, itemInstance);
    } else {
        super::playerDestroy(level, player, x, y, z, data);
    }
}
