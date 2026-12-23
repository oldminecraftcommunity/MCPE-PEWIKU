#include "CraftingPlace.h"
#include "../../../../world/item/ItemInstance.h"
#include "../../../../world/item/crafting/Recipe.h"
#include "../../../../world/level/material/Material.h"
#include "../../../../world/level/tile/StoneSlabTile.h"
#include "../../../../world/level/tile/Tile.h"

// Everything made of stone or sand
static bool isStonecutterItem(const ItemInstance& item) {
    if (item.id < 0 || item.id >= 256 || !Tile::tiles[item.id]) return false;

    const Tile* tile = Tile::tiles[item.id];
    if (tile == Tile::lapisBlock || tile == Tile::furnace || tile == Tile::stonecutterBench) return false;
    if (tile == Tile::stoneSlabHalf && item.getAuxValue() == StoneSlabTile::WOOD_SLAB) return false;
    return tile->material == Material::stone || tile->material == Material::sand;
}

bool hasRecipe(CraftingPlace place, Recipe& recipe) {
    if (place == CraftingPlace::Hands && recipe.getCraftingSize() > Recipe::SIZE_2X2) return false;
    return isStonecutterItem(recipe.getResultItem()) == (place == CraftingPlace::Stonecutter);
}
