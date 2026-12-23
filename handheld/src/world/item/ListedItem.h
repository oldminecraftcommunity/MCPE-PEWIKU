#pragma once
#include "ItemInstance.h"

// An item in a list that is written by hand: a tile or an item, and its variant
struct ListedItem : ItemInstance {
    ListedItem(const Tile* tile, int variant = 0) : ItemInstance(tile, 1, variant) {}
    ListedItem(const Item* item, int variant = 0) : ItemInstance(item, 1, variant) {}
};
