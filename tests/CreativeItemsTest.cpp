#include <doctest/doctest.h>

#include "TestWorld.h"
#include "world/entity/player/Inventory.h"
#include "world/item/CreativeItems.h"
#include "world/item/Item.h"
#include "world/item/ItemInstance.h"
#include "world/level/tile/FireTile.h"
#include "world/level/tile/Tile.h"

#include <set>
#include <utility>

namespace {

const CreativeTab Tabs[] = {CreativeTab::Blocks, CreativeTab::Decorations, CreativeTab::Tools, CreativeTab::Items};

// Blocks that the player gets by using an item, states of other blocks, and what does not work
std::set<int> getHiddenIds() {
    // clang-format off
    const Tile* tiles[] = {
        Tile::water, Tile::calmWater, Tile::lava, Tile::calmLava, Tile::fire, Tile::bed, Tile::sign, Tile::wallSign,
        Tile::door_wood, Tile::door_iron, Tile::reeds, Tile::crops, Tile::carrots, Tile::potatoes, Tile::beetroot,
        Tile::farmland, Tile::melonStem, Tile::stoneSlab,
        Tile::furnace_lit, Tile::redStoneOre_lit, Tile::invisible_bedrock, Tile::grass_carried,
        Tile::info_updateGame1, Tile::info_updateGame2, Tile::info_reserved6
    };
    // clang-format on
    std::set<int> ids;
    for (const Tile* tile : tiles)
        ids.insert(tile->id);
    for (const Item* item : {Item::camera, Item::clock, Item::compass})
        ids.insert(item->id);
    return ids;
}

} // namespace

TEST_CASE("The creative inventory has every item of the game, each one once") {
    initWorldStatics();
    std::set<std::pair<int, int>> variants;
    std::set<int> ids;
    for (CreativeTab tab : Tabs) {
        for (const ItemInstance& item : getCreativeItems(tab)) {
            CAPTURE(item.getDescriptionId());
            CHECK(variants.insert(std::make_pair(item.id, item.getAuxValue())).second);
            ids.insert(item.id);
        }
    }
    const std::set<int> hidden = getHiddenIds();
    for (int id = 0; id < Item::MAX_ITEMS; ++id) {
        if (!Item::items[id]) continue;
        CAPTURE(id);
        CHECK((ids.count(id) + hidden.count(id)) == 1);
    }
}

TEST_CASE("The hotbar of a new creative player is full") {
    initWorldStatics();
    Inventory inventory(nullptr, true);
    for (int slot = 0; slot < Inventory::MAX_SELECTION_SIZE; ++slot)
        CHECK(inventory.getLinked(slot));
}
