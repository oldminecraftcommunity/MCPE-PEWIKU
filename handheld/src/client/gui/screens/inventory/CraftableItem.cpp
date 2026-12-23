#include "CraftableItem.h"
#include "../../../../world/entity/player/Inventory.h"
#include "../../../../world/entity/player/Player.h"
#include "../../../../world/item/Item.h"
#include "../../../../world/item/crafting/CraftingOrder.h"
#include "../../../../world/item/crafting/Recipe.h"
#include "../../../../world/level/tile/Tile.h"
#include <algorithm>

static int countOwnedOf(const ItemPack& owned, const ItemInstance& item) {
    if (Recipe::isAnyAuxValue(&item) || item.getAuxValue() != Recipe::ANY_AUX_VALUE)
        return owned.getCount(ItemPack::getIdForItemInstance(&item));

    // The variants are counted apart, and the recipe takes all of them
    int count = 0;
    ItemInstance variant(item);
    for (int aux = 0; aux < 16; ++aux) {
        variant.setAuxValue(aux);
        count += owned.getCount(ItemPack::getIdForItemInstance(&variant));
    }
    return count;
}

CraftableItem::CraftableItem(Recipe* recipe)
    : result(recipe->getResultItem()), name(result.getName()), order(getCraftingOrder(result)) {
    for (const ItemInstance& item : recipe->getItemPack().getItemInstances())
        ingredients.push_back({item, 0});
}

void CraftableItem::countOwned(const ItemPack& ownedItems) {
    owned = ownedItems.getCount(ItemPack::getIdForItemInstance(&result));
    for (Ingredient& ingredient : ingredients)
        ingredient.owned = countOwnedOf(ownedItems, ingredient.item);
}

bool CraftableItem::canCraft() const {
    return std::all_of(ingredients.begin(), ingredients.end(), [](const Ingredient& ingredient) {
        return ingredient.isEnough();
    });
}

void CraftableItem::craft(Player& player) const {
    if (!canCraft()) return;
    for (const Ingredient& ingredient : ingredients) {
        ItemInstance toRemove = ingredient.item;
        // Plain sandstone goes first when the recipe takes any
        if (toRemove.id == Tile::sandStone->id && toRemove.getAuxValue() == Recipe::ANY_AUX_VALUE) {
            toRemove.setAuxValue(0);
            toRemove.count = player.inventory->removeResource(toRemove, true);
            toRemove.setAuxValue(Recipe::ANY_AUX_VALUE);
        }
        if (toRemove.count > 0) player.inventory->removeResource(toRemove);
    }
    ItemInstance crafted(result);
    player.inventory->add(&crafted);
    if (crafted.count > 0) player.drop(new ItemInstance(crafted), false);
}
