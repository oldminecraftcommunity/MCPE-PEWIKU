#include <doctest/doctest.h>

#include <format>
#include <string>

#include "Golden.h"
#include "TestWorld.h"
#include "world/item/Item.h"
#include "world/item/ItemInstance.h"
#include "world/item/crafting/FurnaceRecipes.h"
#include "world/item/crafting/Recipe.h"
#include "world/item/crafting/Recipes.h"
#include "world/level/tile/entity/FurnaceTileEntity.h"

namespace {

std::string nameOf(const ItemInstance& item) {
    return Item::exists(item.id) ? Item::items[item.id]->getDescriptionId(&item) : "";
}

std::string stack(const ItemInstance& item) {
    return std::format("{}:{}x{}", item.id, item.getAuxValue(), item.count);
}

} // namespace

TEST_CASE("Recipes match their golden file") {
    initWorldStatics();
    std::string text;
    int index = 0;
    for (Recipe* recipe : Recipes::getInstance()->getRecipes()) {
        const ItemInstance result = recipe->getResultItem();
        CAPTURE(index);
        CHECK(!nameOf(result).empty());

        std::string ingredients;
        for (const ItemInstance& item : recipe->getItemPack().getItemInstances()) {
            if (!ingredients.empty()) ingredients += ", ";
            ingredients += stack(item);
        }
        const char* grid = recipe->getCraftingSize() == Recipe::SIZE_3X3 ? "3x3" : "2x2";
        text += std::format(
            "{} {} {} size={} grid={} <- {}\n", index, nameOf(result), stack(result), recipe->size(), grid, ingredients
        );
        ++index;
    }
    checkGolden("recipes", text);
}

TEST_CASE("Furnace recipes and fuel match their golden file") {
    initWorldStatics();
    std::string text;
    for (const auto& [inputId, result] : FurnaceRecipes::getInstance()->getRecipes()) {
        const ItemInstance input(inputId, 1, 0);
        text += std::format("smelt id={} {} -> {} {}\n", inputId, nameOf(input), nameOf(result), stack(result));
    }
    // The data of an item does not change how long it burns
    for (int id = 1; id < Item::MAX_ITEMS; ++id) {
        if (!Item::exists(id)) continue;
        const ItemInstance fuel(id, 1, 0);
        const int burn = FurnaceTileEntity::getBurnDuration(fuel);
        if (burn > 0) text += std::format("fuel id={} {} burns {} ticks\n", id, nameOf(fuel), burn);
    }
    checkGolden("furnace", text);
}
