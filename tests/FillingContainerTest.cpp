#include <doctest/doctest.h>

#include "TestWorld.h"
#include "world/inventory/FillingContainer.h"
#include "world/item/Item.h"
#include "world/item/ItemInstance.h"
#include "world/level/tile/Tile.h"

namespace {

class TestContainer : public FillingContainer
{
public:
    explicit TestContainer(bool isCreative) : FillingContainer(36, 0, 0, isCreative) {}
    void doDrop(ItemInstance*, bool) override {}
};

} // namespace

TEST_CASE("Survival items stay in a world that was switched to creative") {
    initWorldStatics();
    TestContainer survival(false);
    ItemInstance planks(Tile::wood, 12);
    ItemInstance sword(Item::sword_iron, 1, 7);
    survival.setItem(0, &planks);
    survival.setItem(5, &sword);
    const ListTag saved = survival.save();
    REQUIRE(saved.size() == 2);

    TestContainer creative(true);
    creative.load(saved);
    creative.load(saved);
    const ListTag kept = creative.save();
    REQUIRE(kept.size() == 2);

    TestContainer back(false);
    back.load(kept);
    REQUIRE(back.getItem(0));
    CHECK(back.getItem(0)->id == Tile::wood->id);
    CHECK(back.getItem(0)->count == 12);
    REQUIRE(back.getItem(5));
    CHECK(back.getItem(5)->getAuxValue() == 7);
    CHECK_FALSE(back.getItem(1));
}

TEST_CASE("A creative container without loaded items saves nothing") {
    TestContainer creative(true);
    CHECK(creative.save().size() == 0);
}
