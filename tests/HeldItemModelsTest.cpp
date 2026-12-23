#include <doctest/doctest.h>

#include <map>

#include "TestWorld.h"
#include "client/renderer/HeldItemModels.h"
#include "world/item/Item.h"
#include "world/item/ItemInstance.h"
#include "world/level/tile/Tile.h"

TEST_CASE("Every variant of an item has a model within the table") {
    initWorldStatics();
    for (int id = 1; id < Item::MAX_ITEMS; ++id) {
        if (!Item::exists(id)) continue;
        for (int variant : {-32768, -201, -1, 0, 7, 16, 311, 312, 65535}) {
            CAPTURE(id);
            CAPTURE(variant);
            const int number = HeldItemModels::numberOf(ItemInstance(id, 1, variant));
            CHECK(number >= 0);
            CHECK(number < HeldItemModels::Count);
        }
    }
}

TEST_CASE("Different items do not share a model") {
    initWorldStatics();
    std::map<int, int> owners;
    for (int id = 1; id < Item::MAX_ITEMS; ++id) {
        if (!Item::exists(id)) continue;
        for (int variant = 0; variant < 16; ++variant) {
            const int number = HeldItemModels::numberOf(ItemInstance(id, 1, variant));
            CAPTURE(number);
            CHECK(owners.emplace(number, id).first->second == id);
        }
    }
    CHECK(
        HeldItemModels::numberOf(ItemInstance(Tile::cloth, 1, 1)) !=
        HeldItemModels::numberOf(ItemInstance(Tile::cloth, 1, 14))
    );
}
