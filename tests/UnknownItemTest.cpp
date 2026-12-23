#include <doctest/doctest.h>

#include <memory>
#include <utility>
#include <vector>

#include "TestWorld.h"
#include "nbt/Tag.h"
#include "world/item/Item.h"
#include "world/item/ItemInstance.h"
#include "world/level/tile/entity/ChestTileEntity.h"

namespace {

CompoundTag itemTag(int id, int slot) {
    CompoundTag tag = ItemInstance(id, 1, 0).save();
    tag.putByte("Slot", (char)slot);
    return tag;
}

std::vector<int> unknownIds() {
    std::vector<int> ids = {-32768, -1, 0, Item::MAX_ITEMS, 32767};
    for (int id = 1; id < Item::MAX_ITEMS; ++id)
        if (!Item::items[id]) ids.push_back(id);
    return ids;
}

} // namespace

TEST_CASE("An unknown item of a saved world loads as an empty slot") {
    initWorldStatics();
    for (int id : unknownIds()) {
        CAPTURE(id);
        const CompoundTag tag = itemTag(id, 0);
        ItemInstance item(Item::coal);
        item.load(tag);
        CHECK(item.isNull());
        CHECK_FALSE(std::unique_ptr<ItemInstance>(ItemInstance::fromTag(tag)));
    }
}

TEST_CASE("A chest loses only its unknown items") {
    initWorldStatics();
    ListTag items;
    items.add(itemTag(5000, 0));
    items.add(itemTag(Item::coal->id, 1));
    CompoundTag tag;
    tag.put("Items", std::move(items));

    ChestTileEntity chest;
    chest.load(tag);
    CHECK(ItemInstance::matchesNulls(chest.getItem(0), nullptr));
    REQUIRE(chest.getItem(1));
    CHECK(*chest.getItem(1) == ItemInstance(Item::coal));
}
