#include "HeldItemModels.h"
#include "../../world/item/ItemInstance.h"
#include "../../world/level/tile/LeafTile.h"
#include "../../world/level/tile/Tile.h"

int HeldItemModels::numberOf(const ItemInstance& item) {
    // The variant may be any number: it comes from saved worlds and other players
    const int variant = item.getAuxValue();
    if (item.id == Tile::cloth->id) return 200 + (variant & 15);
    if (item.id == Tile::treeTrunk->id) return 216 + (variant & 3);
    if (item.id == Tile::sapling->id) return 220 + (variant & 3);
    if (item.id == Tile::stoneSlabHalf->id) return 224 + (variant & 7);
    if (item.id == Tile::leaves->id) return 232 + (variant & LeafTile::LEAF_TYPE_MASK);
    return item.id;
}
