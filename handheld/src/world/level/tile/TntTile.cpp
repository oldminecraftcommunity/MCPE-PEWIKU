#include "TntTile.h"

#include "../Level.h"
#include "../material/Material.h"
#include "../../entity/item/PrimedTnt.h"
#include "../../entity/player/Player.h"
#include "../../item/Item.h"
#include "../../item/ItemInstance.h"
#include "../../../util/Random.h"

static void addLitTnt(Level* level, int x, int y, int z, Entity* igniter) {
    PrimedTnt* tnt = new PrimedTnt(level, x + 0.5f, y + 0.5f, z + 0.5f, igniter);
    level->addEntity(tnt);
    level->playSound(tnt, "random.fuse", 1, 1.0f);
}

TntTile::TntTile(int id, int tex) : super(id, tex, Material::explosive) {}

int TntTile::getTexture(int face) {
    if (face == 0) return tex + 2;
    if (face == 1) return tex + 1;
    return tex;
}

int TntTile::getResourceCount(Random* random) {
    return 1;
}

void TntTile::neighborChanged(Level* level, int x, int y, int z, int type) {
    if (type <= 0 || !Tile::tiles[type]->isSignalSource()) return;
    if (level->hasNeighborSignal(x, y, z)) ignite(level, x, y, z, nullptr);
}

bool TntTile::use(Level* level, int x, int y, int z, Player* player) {
    ItemInstance* carried = player->getSelectedItem();
    if (!carried || carried->id != Item::flintAndSteel->id) return super::use(level, x, y, z, player);

    carried->hurt(1);
    ignite(level, x, y, z, player);
    return true;
}

void TntTile::destroy(Level* level, int x, int y, int z, int data) {
    if (level->isClientSide || !(data & EXPLODE_BIT)) return;
    addLitTnt(level, x, y, z, nullptr);
}

// Goes off sooner than TNT lit by hand
void TntTile::wasExploded(Level* level, int x, int y, int z, Entity* source) {
    PrimedTnt* primed = new PrimedTnt(level, x + 0.5f, y + 0.5f, z + 0.5f, source);
    primed->life = level->random.nextInt(primed->life / 4) + primed->life / 8;
    level->addEntity(primed);
}

void TntTile::ignite(Level* level, int x, int y, int z, Entity* igniter) {
    if (!level->isClientSide) addLitTnt(level, x, y, z, igniter);
    level->setTile(x, y, z, 0);
}
