#include "ChestTile.h"
#include "entity/ChestTileEntity.h"
#include "../Level.h"
#include "../material/Material.h"
#include "../../Facing.h"
#include "../../entity/item/ItemEntity.h"
#include "../../entity/player/Player.h"

ChestTile::ChestTile(int id) : super(id, Material::wood) {
    tex = 10 + 16;
    setShape(0.025f, 0, 0.025f, 0.975f, 0.95f, 0.975f);
}

bool ChestTile::isSolidRender() {
    return false;
}

bool ChestTile::isCubeShaped() {
    return false;
}

int ChestTile::getRenderShape() {
    return Tile::SHAPE_ENTITYTILE_ANIMATED;
}

void ChestTile::setPlacedBy(Level* level, int x, int y, int z, Mob* by) {
    constexpr int Facings[4] = {Facing::NORTH, Facing::EAST, Facing::SOUTH, Facing::WEST};
    level->setData(x, y, z, Facings[Mth::floor(by->yRot * 4 / 360 + 0.5f) & 3]);
}

int ChestTile::getTexture(LevelSource* level, int x, int y, int z, int face) {
    if (face == Facing::UP || face == Facing::DOWN) return tex - 1;
    return face == level->getData(x, y, z) ? tex + 1 : tex;
}

int ChestTile::getTexture(int face) {
    if (face == Facing::UP || face == Facing::DOWN) return tex - 1;
    return face == Facing::SOUTH ? tex + 1 : tex;
}

void ChestTile::onRemove(Level* level, int x, int y, int z) {
    TileEntity* te = level->getTileEntity(x, y, z);
    if (!level->isClientSide && TileEntity::isType(te, TileEntityType::Chest)) {
        ChestTileEntity* chest = static_cast<ChestTileEntity*>(te);
        // The other half keeps its items
        chest->unpair();
        for (int i = 0; i < chest->getContainerSize(); i++) {
            ItemInstance* item = chest->getItem(i);
            if (item == nullptr) continue;

            const float xo = random.nextFloat() * 0.8f + 0.1f;
            const float yo = random.nextFloat() * 0.8f + 0.1f;
            const float zo = random.nextFloat() * 0.8f + 0.1f;

            while (item->count > 0) {
                const int count = Mth::Min(random.nextInt(21) + 10, item->count);
                item->count -= count;

                ItemEntity* itemEntity =
                    new ItemEntity(level, x + xo, y + yo, z + zo, ItemInstance(item->id, count, item->getAuxValue()));
                const float pow = 0.05f;
                itemEntity->xd = (float)random.nextGaussian() * pow;
                itemEntity->yd = (float)random.nextGaussian() * pow + 0.2f;
                itemEntity->zd = (float)random.nextGaussian() * pow;
                level->addEntity(itemEntity);
            }
        }
    }
    super::onRemove(level, x, y, z);
}

bool ChestTile::use(Level* level, int x, int y, int z, Player* player) {
    TileEntity* te = level->getTileEntity(x, y, z);
    if (level->isClientSide || !TileEntity::isType(te, TileEntityType::Chest)) return true;

    ChestTileEntity* chest = static_cast<ChestTileEntity*>(te);
    if (chest->canOpen()) chest->openBy(player);
    return true;
}

TileEntity* ChestTile::newTileEntity() {
    return TileEntityFactory::createTileEntity(TileEntityType::Chest);
}
