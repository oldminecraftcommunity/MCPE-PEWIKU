#pragma once
#include "ListedItem.h"
#include <vector>

// The tabs of the creative inventory
enum class CreativeTab { Blocks, Decorations, Tools, Items };

// Everything the creative inventory offers, what builders need most comes first.
// Without the blocks that are only a state of another one, like a lit furnace.
std::vector<ListedItem> getCreativeItems(CreativeTab tab);
