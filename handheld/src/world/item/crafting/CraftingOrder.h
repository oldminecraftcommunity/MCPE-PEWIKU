#pragma once

class ItemInstance;

// The place of a recipe in the list of its category: what players craft most often comes first.
// A result without a place goes to the end.
int getCraftingOrder(const ItemInstance& result);
