#include "CreativeItems.h"
#include "Item.h"
#include "CoalItem.h"
#include "DyePowderItem.h"
#include "MonsterPlacerItem.h"
#include "ShearsItem.h"
#include "../level/tile/Tile.h"
#include "../level/tile/ClothTile.h"
#include "../level/tile/LeafTile.h"
#include "../level/tile/QuartzBlockTile.h"
#include "../level/tile/SandStoneTile.h"
#include "../level/tile/StoneSlabTile.h"
#include "../level/tile/TallGrass.h"
#include "../level/tile/TreeTile.h"

using ItemList = std::vector<ListedItem>;

constexpr int DyeColors[] = {
    DyePowderItem::WHITE, DyePowderItem::SILVER, DyePowderItem::GRAY,    DyePowderItem::BLACK,
    DyePowderItem::BROWN, DyePowderItem::RED,    DyePowderItem::ORANGE,  DyePowderItem::YELLOW,
    DyePowderItem::LIME,  DyePowderItem::GREEN,  DyePowderItem::CYAN,    DyePowderItem::LIGHT_BLUE,
    DyePowderItem::BLUE,  DyePowderItem::PURPLE, DyePowderItem::MAGENTA, DyePowderItem::PINK,
};

// A material comes with its stairs and slabs
static ItemList getBlocks() {
    // clang-format off
    ItemList items = {
        Tile::wood, Tile::stairs_wood, { Tile::stoneSlabHalf, StoneSlabTile::WOOD_SLAB },
        { Tile::treeTrunk, TreeTile::NORMAL_TRUNK },
        { Tile::treeTrunk, TreeTile::DARK_TRUNK },
        { Tile::treeTrunk, TreeTile::BIRCH_TRUNK },

        Tile::stoneBrick, Tile::stairs_stone, { Tile::stoneSlabHalf, StoneSlabTile::COBBLESTONE_SLAB }, Tile::mossStone,
        Tile::rock, { Tile::stoneSlabHalf, StoneSlabTile::STONE_SLAB },
        { Tile::stoneBrickSmooth, 0 }, { Tile::stoneBrickSmooth, 1 }, { Tile::stoneBrickSmooth, 2 },
        Tile::stairs_stoneBrickSmooth, { Tile::stoneSlabHalf, StoneSlabTile::SMOOTHBRICK_SLAB },
        Tile::redBrick, Tile::stairs_brick, { Tile::stoneSlabHalf, StoneSlabTile::BRICK_SLAB },

        { Tile::sandStone, SandStoneTile::TYPE_DEFAULT },
        { Tile::sandStone, SandStoneTile::TYPE_HEIROGLYPHS },
        { Tile::sandStone, SandStoneTile::TYPE_SMOOTHSIDE },
        Tile::stairs_sandStone, { Tile::stoneSlabHalf, StoneSlabTile::SAND_SLAB },
        { Tile::quartzBlock, QuartzBlockTile::TYPE_DEFAULT },
        { Tile::quartzBlock, QuartzBlockTile::TYPE_CHISELED },
        { Tile::quartzBlock, QuartzBlockTile::TYPE_LINES },
        Tile::stairs_quartz,
        Tile::netherBrick, Tile::stairs_netherBricks, Tile::netherrack,

        Tile::glass, Tile::thinGlass,
        Tile::ironBlock, Tile::goldBlock, Tile::emeraldBlock, Tile::lapisBlock,

        Tile::grass, Tile::dirt, Tile::sand, Tile::gravel, Tile::clay, Tile::snow, Tile::ice,
        Tile::obsidian, Tile::glowingObsidian, Tile::unbreakable,
        Tile::coalOre, Tile::ironOre, Tile::goldOre, Tile::emeraldOre, Tile::lapisOre, Tile::redStoneOre
    };
    // clang-format on
    for (int color : DyeColors)
        items.push_back({Tile::cloth, ClothTile::getTileDataForItemAuxValue(color)});
    return items;
}

static ItemList getDecorations() {
    // clang-format off
    return {
        Tile::torch, Tile::lightGem,
        Item::door_wood, Item::door_iron, Tile::trapdoor, Tile::ladder, Tile::fence, Tile::fenceGate,
        Tile::workBench, Tile::stonecutterBench, Tile::furnace, Tile::chest,
        Item::bed, Tile::bookshelf, Item::painting, Item::sign, Tile::netherReactor,

        { Tile::sapling, 0 }, { Tile::sapling, 1 }, { Tile::sapling, 2 },
        { Tile::leaves, LeafTile::NORMAL_LEAF },
        { Tile::leaves, LeafTile::EVERGREEN_LEAF },
        { Tile::leaves, LeafTile::BIRCH_LEAF },
        { Tile::tallgrass, TallGrass::TALL_GRASS },
        { Tile::tallgrass, TallGrass::FERN },
        { Tile::tallgrass, TallGrass::DEAD_SHRUB },
        Tile::flower, Tile::rose, Tile::mushroom1, Tile::mushroom2,
        Item::reeds, Tile::cactus, Tile::melon, Tile::web, Tile::topSnow
    };
    // clang-format on
}

static ItemList getTools() {
    // clang-format off
    return {
        Item::flintAndSteel, Tile::tnt, Item::shears, Item::bow, Item::arrow, Item::snowBall, Item::egg,

        Item::sword_emerald, Item::pickAxe_emerald, Item::hatchet_emerald, Item::shovel_emerald, Item::hoe_emerald,
        Item::sword_iron, Item::pickAxe_iron, Item::hatchet_iron, Item::shovel_iron, Item::hoe_iron,
        Item::sword_stone, Item::pickAxe_stone, Item::hatchet_stone, Item::shovel_stone, Item::hoe_stone,
        Item::sword_wood, Item::pickAxe_wood, Item::hatchet_wood, Item::shovel_wood, Item::hoe_wood,
        Item::sword_gold, Item::pickAxe_gold, Item::hatchet_gold, Item::shovel_gold, Item::hoe_gold,

        Item::helmet_diamond, Item::chestplate_diamond, Item::leggings_diamond, Item::boots_diamond,
        Item::helmet_iron, Item::chestplate_iron, Item::leggings_iron, Item::boots_iron,
        Item::helmet_chain, Item::chestplate_chain, Item::leggings_chain, Item::boots_chain,
        Item::helmet_gold, Item::chestplate_gold, Item::leggings_gold, Item::boots_gold,
        Item::helmet_cloth, Item::chestplate_cloth, Item::leggings_cloth, Item::boots_cloth
    };
    // clang-format on
}

// What works in creative mode comes first: spawn eggs, seeds and dyes
static ItemList getOtherItems() {
    ItemList items;
    for (int i = 0; i < MonsterPlacerItem::NumEggs; ++i)
        items.push_back({Item::spawnEgg, MonsterPlacerItem::Eggs[i].mobType});
    for (Item* seeds : {Item::seeds_wheat, Item::seeds_melon, Item::seeds_beetroot, Item::carrot, Item::potato})
        items.push_back(seeds);
    for (int color : DyeColors)
        items.push_back({Item::dye_powder, color});

    // clang-format off
    const ItemList materials = {
        Item::apple, Item::bread, Item::mushroomStew, Item::beetrootSoup, Item::melon,
        Item::potatoBaked, Item::beetroot,
        Item::porkChop_raw, Item::porkChop_cooked, Item::beef_raw, Item::beef_cooked,
        Item::chicken_raw, Item::chicken_cooked, Item::wheat, Item::sugar,

        { Item::coal, CoalItem::STONE_COAL }, { Item::coal, CoalItem::CHAR_COAL },
        Item::ironIngot, Item::goldIngot, Item::emerald,
        Item::stick, Item::bowl, Item::string, Item::feather, Item::flint, Item::sulphur, Item::bone,
        Item::leather, Item::slimeBall, Item::paper, Item::book,
        Item::clay, Item::brick, Item::netherbrick, Item::netherQuartz, Item::yellowDust
    };
    // clang-format on
    items.insert(items.end(), materials.begin(), materials.end());
    return items;
}

ItemList getCreativeItems(CreativeTab tab) {
    switch (tab) {
    case CreativeTab::Blocks: return getBlocks();
    case CreativeTab::Decorations: return getDecorations();
    case CreativeTab::Tools: return getTools();
    case CreativeTab::Items: return getOtherItems();
    }
    return {};
}
