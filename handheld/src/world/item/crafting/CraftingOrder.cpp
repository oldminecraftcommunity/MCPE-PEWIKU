#include "CraftingOrder.h"
#include "../DyePowderItem.h"
#include "../Item.h"
#include "../ListedItem.h"
#include "../ShearsItem.h"
#include "../../level/tile/Tile.h"
#include "../../level/tile/ClothTile.h"
#include "../../level/tile/SandStoneTile.h"
#include "../../level/tile/StoneSlabTile.h"
#include <algorithm>
#include <vector>

static std::vector<ListedItem> createList() {
    // clang-format off
    std::vector<ListedItem> list = {
        // Building
        Tile::wood, Item::stick, Tile::workBench, Tile::torch, Tile::chest, Tile::furnace, Tile::stonecutterBench,
        Item::bed, Item::door_wood, Tile::ladder, Tile::trapdoor, Tile::fence, Tile::fenceGate,
        Tile::stairs_wood, { Tile::stoneSlabHalf, StoneSlabTile::WOOD_SLAB },
        Tile::thinGlass, Tile::lightGem, Tile::clay, Tile::snow, Tile::netherReactor,

        // Building with the stonecutter
        { Tile::stoneSlabHalf, StoneSlabTile::COBBLESTONE_SLAB }, Tile::stairs_stone,
        Tile::stoneBrickSmooth, { Tile::stoneSlabHalf, StoneSlabTile::SMOOTHBRICK_SLAB }, Tile::stairs_stoneBrickSmooth,
        { Tile::stoneSlabHalf, StoneSlabTile::STONE_SLAB },
        Tile::redBrick, { Tile::stoneSlabHalf, StoneSlabTile::BRICK_SLAB }, Tile::stairs_brick,
        { Tile::sandStone, SandStoneTile::TYPE_DEFAULT },
        { Tile::sandStone, SandStoneTile::TYPE_SMOOTHSIDE },
        { Tile::sandStone, SandStoneTile::TYPE_HEIROGLYPHS },
        { Tile::stoneSlabHalf, StoneSlabTile::SAND_SLAB }, Tile::stairs_sandStone,
        Tile::quartzBlock, Tile::stairs_quartz, Tile::netherBrick, Tile::stairs_netherBricks,

        // Tools, the best material first
        Item::arrow, Item::bow, Tile::tnt,
        Item::pickAxe_emerald, Item::sword_emerald, Item::hatchet_emerald, Item::shovel_emerald, Item::hoe_emerald,
        Item::pickAxe_iron, Item::sword_iron, Item::hatchet_iron, Item::shovel_iron, Item::hoe_iron,
        Item::flintAndSteel, Item::shears,
        Item::pickAxe_stone, Item::sword_stone, Item::hatchet_stone, Item::shovel_stone, Item::hoe_stone,
        Item::pickAxe_wood, Item::sword_wood, Item::hatchet_wood, Item::shovel_wood, Item::hoe_wood,
        Item::pickAxe_gold, Item::sword_gold, Item::hatchet_gold, Item::shovel_gold, Item::hoe_gold,

        // Food and armor, the best material first
        Item::bread, Item::mushroomStew, Item::beetrootSoup, Item::bowl,
        Item::chestplate_diamond, Item::leggings_diamond, Item::helmet_diamond, Item::boots_diamond,
        Item::chestplate_iron, Item::leggings_iron, Item::helmet_iron, Item::boots_iron,
        Item::chestplate_gold, Item::leggings_gold, Item::helmet_gold, Item::boots_gold,
        Item::chestplate_cloth, Item::leggings_cloth, Item::helmet_cloth, Item::boots_cloth,
        Item::sugar, Item::seeds_melon, Tile::melon,

        // Decorations and storage
        Item::sign, Item::painting, Item::paper, Item::book, Tile::bookshelf,
        Tile::ironBlock, Item::ironIngot, Tile::goldBlock, Item::goldIngot,
        Tile::emeraldBlock, Item::emerald, Tile::lapisBlock
    };
    // clang-format on
    constexpr int Colors[] = {
        DyePowderItem::WHITE, DyePowderItem::RED,    DyePowderItem::ORANGE,  DyePowderItem::YELLOW,
        DyePowderItem::LIME,  DyePowderItem::GREEN,  DyePowderItem::CYAN,    DyePowderItem::LIGHT_BLUE,
        DyePowderItem::BLUE,  DyePowderItem::PURPLE, DyePowderItem::MAGENTA, DyePowderItem::PINK,
    };
    for (int color : Colors)
        list.push_back({Tile::cloth, ClothTile::getTileDataForItemAuxValue(color)});
    for (int color : Colors)
        list.push_back({Item::dye_powder, color});
    return list;
}

int getCraftingOrder(const ItemInstance& result) {
    static const std::vector<ListedItem> list = createList();
    const auto place = std::find_if(list.begin(), list.end(), [&](const ItemInstance& item) {
        return item.id == result.id && item.getAuxValue() == result.getAuxValue();
    });
    return (int)(place - list.begin());
}
