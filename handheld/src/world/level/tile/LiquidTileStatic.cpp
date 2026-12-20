#include "LiquidTileStatic.h"

#include "../material/Material.h"
#include "../Level.h"

LiquidTileStatic::LiquidTileStatic(int id, const Material* material)
:	super(id, material)
{
    setTicking(false);
    if (material == Material::lava) setTicking(true);
}

void LiquidTileStatic::neighborChanged(Level* level, int x, int y, int z, int type) {
    super::neighborChanged(level, x, y, z, type);
    if (level->getTile(x, y, z) == id) {
        setDynamic(level, x, y, z);
    }
}

void LiquidTileStatic::tick(Level* level, int x, int y, int z, Random* random) {
    if (material == Material::lava) trySpreadFire(level, x, y, z, random);
}

void LiquidTileStatic::setDynamic(Level* level, int x, int y, int z) {
    int d = level->getData(x, y, z);
    level->noNeighborUpdate = true;
    level->setTileAndDataNoUpdate(x, y, z, id - 1, d);
    level->setTilesDirty(x, y, z, x, y, z);
    level->addToTickNextTick(x, y, z, id - 1, getTickDelay());
    level->noNeighborUpdate = false;
}
