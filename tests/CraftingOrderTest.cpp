#include <doctest/doctest.h>

#include "TestWorld.h"
#include "world/item/ItemInstance.h"
#include "world/item/crafting/CraftingOrder.h"
#include "world/item/crafting/Recipe.h"
#include "world/item/crafting/Recipes.h"

TEST_CASE("Every recipe has a place in the crafting list") {
    initWorldStatics();
    const int end = getCraftingOrder(ItemInstance());
    for (Recipe* recipe : Recipes::getInstance()->getRecipes()) {
        const ItemInstance result = recipe->getResultItem();
        CAPTURE(result.getDescriptionId());
        CAPTURE(result.getAuxValue());
        CHECK(getCraftingOrder(result) < end);
    }
}
