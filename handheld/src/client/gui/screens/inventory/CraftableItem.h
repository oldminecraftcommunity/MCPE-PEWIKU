#pragma once
#include "../../../../world/item/ItemInstance.h"
#include <string>
#include <vector>

class ItemPack;
class Player;
class Recipe;

// Something the player can craft, and what is still missing for it
class CraftableItem
{
public:
    struct Ingredient {
        ItemInstance item;
        int owned;
        bool isEnough() const { return owned >= item.count; }
    };

    explicit CraftableItem(Recipe* recipe);

    void countOwned(const ItemPack& owned);
    bool canCraft() const;
    // Takes the ingredients from the inventory and gives the result
    void craft(Player& player) const;

    const ItemInstance result;
    const std::string name;
    const int order; // in the list of the category
    int owned = 0;   // results that the player already has
    std::vector<Ingredient> ingredients;
};
