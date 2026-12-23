#include <doctest/doctest.h>

#include <algorithm>
#include <array>
#include <cstddef>
#include <format>
#include <iterator>
#include <string>
#include <utility>

#include "Golden.h"
#include "MobArena.h"
#include "TestWorld.h"
#include "util/Random.h"
#include "world/item/ArmorItem.h"
#include "world/item/FoodItem.h"
#include "world/item/Item.h"
#include "world/item/ItemInstance.h"
#include "world/level/material/Material.h"
#include "world/level/tile/LeafTile.h"
#include "world/level/tile/Tile.h"
#include "world/phys/Vec3.h"

namespace {

constexpr int DataValues = 16;
constexpr int Faces = 6;
constexpr std::size_t LineWidth = 100;

using ByData = std::array<std::string, DataValues>;

struct TileAccess : Tile {
    static int spawnAux(Tile& tile, int data) { return (tile.*&TileAccess::getSpawnResourcesAuxValue)(data); }
};

template <class T> std::string text(const T& value) {
    return std::format("{}", value);
}

template <class F> ByData byData(F value) {
    ByData values;
    for (int data = 0; data < DataValues; ++data)
        values[data] = value(data);
    return values;
}

// The value alone if all data have it, else "first-last=value" for each run of equal ones
void addByData(std::string& out, const std::string& name, const std::string& label, const ByData& values) {
    const std::string start = name + " " + label + " by data:";
    std::string line = start;
    for (int first = 0, last = 0; first < DataValues; first = ++last) {
        while (last + 1 < DataValues && values[last + 1] == values[first])
            ++last;
        std::string run = values[first].empty() ? "-" : values[first];
        if (first != 0 || last != DataValues - 1) {
            const std::string range = first == last ? text(first) : std::format("{}-{}", first, last);
            run = range + "=" + run;
        }
        if (line != start && line.size() + run.size() >= LineWidth) {
            out += line + "\n";
            line = start;
        }
        line += " " + run;
    }
    out += line + "\n";
}

std::string lineName(int id, const std::string& descriptionId) {
    return std::format("{} {}", id, descriptionId.empty() ? "-" : descriptionId);
}

std::string materialName(const Material* material) {
    const std::pair<const Material*, const char*> names[] = {
        {Material::air, "air"},
        {Material::dirt, "dirt"},
        {Material::wood, "wood"},
        {Material::stone, "stone"},
        {Material::metal, "metal"},
        {Material::water, "water"},
        {Material::lava, "lava"},
        {Material::leaves, "leaves"},
        {Material::plant, "plant"},
        {Material::replaceable_plant, "replaceable_plant"},
        {Material::sponge, "sponge"},
        {Material::cloth, "cloth"},
        {Material::fire, "fire"},
        {Material::sand, "sand"},
        {Material::decoration, "decoration"},
        {Material::glass, "glass"},
        {Material::explosive, "explosive"},
        {Material::coral, "coral"},
        {Material::ice, "ice"},
        {Material::topSnow, "topSnow"},
        {Material::snow, "snow"},
        {Material::cactus, "cactus"},
        {Material::clay, "clay"},
        {Material::vegetable, "vegetable"},
        {Material::portal, "portal"},
        {Material::cake, "cake"},
        {Material::web, "web"},
    };
    for (const auto& [known, name] : names)
        if (known == material) return name;
    return "unknown";
}

void addLooks(std::string& out, const std::string& name, Tile& tile) {
    out += std::format(
        "{} look: tex={} shape={} layer={} solidRender={:d} cube={:d} turnedSides={} category={}\n", name, tile.tex,
        tile.getRenderShape(), tile.getRenderLayer(), tile.isSolidRender(), tile.isCubeShaped(), tile.turnedSides,
        tile.category
    );
}

void addPhysics(std::string& out, const std::string& name, Tile& tile) {
    out += std::format(
        "{} physics: material={} destroy={} friction={} gravity={} tickDelay={} signal={:d} pick={:d}\n", name,
        materialName(tile.material), tile.destroySpeed, tile.friction, tile.gravity, tile.getTickDelay(),
        tile.isSignalSource(), tile.mayPick()
    );
    out += std::format(
        "{} explosion: field={} resistance={}\n", name, tile.explosionResistance, tile.getExplosionResistance(nullptr)
    );
}

void addArrays(std::string& out, const std::string& name, const Tile& tile) {
    const int id = tile.id;
    out += std::format(
        "{} arrays: sendData={:d} ticks={:d} solid={:d} entity={:d} lightBlock={} translucent={:d} emission={}\n", name,
        Tile::sendTileData[id], Tile::shouldTick[id], Tile::solid[id], Tile::isEntityTile[id], Tile::lightBlock[id],
        Tile::translucent[id], Tile::lightEmission[id]
    );
}

void addSound(std::string& out, const std::string& name, const Tile& tile) {
    const Tile::SoundType& sound = *tile.soundType;
    out += std::format(
        "{} sound: volume={} pitch={} break={} step={}\n", name, sound.getVolume(), sound.getPitch(),
        sound.getBreakSound(), sound.getStepSound()
    );
}

// One line for all the faces that have the same textures
void addTexturesByData(std::string& out, const std::string& name, Tile& tile) {
    std::array<ByData, Faces> faces;
    for (int face = 0; face < Faces; ++face)
        faces[face] = byData([&](int data) { return text(tile.getTexture(face, data)); });

    for (auto face = faces.begin(); face != faces.end(); ++face) {
        if (std::find(faces.begin(), face, *face) != face) continue;
        std::string same;
        for (auto other = face; other != faces.end(); ++other)
            if (*other == *face) same += text(std::distance(faces.begin(), other));
        addByData(out, name, "texture of faces " + same, *face);
    }
}

void addTextures(std::string& out, const std::string& name, Tile& tile) {
    out += name + " texture without data, faces 0-5:";
    for (int face = 0; face < Faces; ++face)
        out += " " + text(tile.getTexture(face));
    out += "\n";
    addTexturesByData(out, name, tile);
    addByData(out, name, "color", byData([&](int data) {
                  return std::format("{:06x}", (unsigned)tile.getColor(data));
              }));
}

void addDrops(std::string& out, const std::string& name, Tile& tile) {
    addByData(out, name, "resource", byData([&](int data) {
                  Random random(1);
                  return text(tile.getResource(data, &random));
              }));
    addByData(out, name, "resource aux", byData([&](int data) { return text(TileAccess::spawnAux(tile, data)); }));
    Random random(1);
    out += std::format("{} resource count: {}\n", name, tile.getResourceCount(&random));
}

std::string box(const Tile& tile) {
    return std::format("{},{},{},{},{},{}", tile.xx0, tile.yy0, tile.zz0, tile.xx1, tile.yy1, tile.zz1);
}

// The shape that a block with this data takes with air around it
std::string shapeWith(Level& level, Tile& tile, int data) {
    constexpr int X = 8, Y = Floor + 4, Z = 8;
    level.setTileAndDataNoUpdate(X, Y, Z, tile.id, data);
    REQUIRE(level.getTile(X, Y, Z) == tile.id);
    REQUIRE(level.getData(X, Y, Z) == data);

    // These two have no updateShape: other methods change their shape, which is a full cube at first
    if (&tile == Tile::ladder || &tile == Tile::torch) tile.setShape(0, 0, 0, 1, 1, 1);
    tile.updateDefaultShape();
    tile.updateShape(&level, X, Y, Z);
    if (&tile == Tile::ladder) tile.getTileAABB(&level, X, Y, Z);
    if (&tile == Tile::torch)
        tile.clip(&level, X, Y, Z, Vec3(X + 0.5f, Y + 2.0f, Z + 0.5f), Vec3(X + 0.5f, Y - 1.0f, Z + 0.5f));
    return box(tile);
}

// Blocks are shared by all tests, so the shape is put back
void addShape(std::string& out, const std::string& name, Level& level, Tile& tile) {
    const float x0 = tile.xx0, y0 = tile.yy0, z0 = tile.zz0, x1 = tile.xx1, y1 = tile.yy1, z1 = tile.zz1;
    addByData(out, name, "bounds", byData([&](int data) { return shapeWith(level, tile, data); }));
    tile.setShape(x0, y0, z0, x1, y1, z1);
}

std::string describeTiles(Level& level) {
    std::string out;
    for (Tile* tile : Tile::tiles) {
        if (!tile) continue;
        const std::string name = lineName(tile->id, tile->getDescriptionId());
        addLooks(out, name, *tile);
        addPhysics(out, name, *tile);
        addArrays(out, name, *tile);
        addSound(out, name, *tile);
        addTextures(out, name, *tile);
        addDrops(out, name, *tile);
        addShape(out, name, level, *tile);
    }
    return out;
}

void addBasics(std::string& out, const std::string& name, Item& item) {
    out += std::format(
        "{} stack: category={} max={} maxDamage={} depletes={:d} byData={:d}\n", name, item.category,
        item.getMaxStackSize(), item.getMaxDamage(), item.canBeDepleted(), item.isStackedByData()
    );
    out += std::format(
        "{} kind: handEquipped={:d} mirrored={:d} food={:d} armor={:d} seed={:d}\n", name, item.isHandEquipped(),
        item.isMirroredArt(), item.isFood(), item.isArmor(), item.isSeed()
    );

    ItemInstance instance(item.id, 1, 0);
    const Item* remaining = item.getCraftingRemainingItem();
    out += std::format(
        "{} use: animation={} duration={} attack={} remaining={}\n", name, (int)item.getUseAnimation(),
        item.getUseDuration(&instance), item.getAttackDamage(nullptr), remaining ? remaining->id : 0
    );
}

void addValuesByData(std::string& out, const std::string& name, Item& item) {
    addByData(out, name, "descriptionId", byData([&](int data) {
                  const ItemInstance instance(item.id, 1, data);
                  return item.getDescriptionId(&instance);
              }));
    addByData(out, name, "icon", byData([&](int data) { return text(item.getIcon(data)); }));
    addByData(out, name, "level data", byData([&](int data) { return text(item.getLevelDataForAuxValue(data)); }));
}

void addMining(std::string& out, const std::string& name, Item& item) {
    const std::pair<const char*, Tile*> blocks[] = {
        {"stone", Tile::rock},      {"dirt", Tile::dirt},         {"wood", Tile::wood},     {"wool", Tile::cloth},
        {"ironOre", Tile::ironOre}, {"obsidian", Tile::obsidian}, {"leaves", Tile::leaves},
    };
    ItemInstance instance(item.id, 1, 0);
    std::string speeds = name + " destroy speed:";
    std::string special = name + " destroys special:";
    for (const auto& [blockName, tile] : blocks) {
        speeds += std::format(" {}={}", blockName, item.getDestroySpeed(&instance, tile));
        special += std::format(" {}={:d}", blockName, item.canDestroySpecial(tile));
    }
    out += speeds + "\n" + special + "\n";
}

void addFoodAndArmor(std::string& out, const std::string& name, Item& item) {
    if (item.isFood()) {
        FoodItem& food = static_cast<FoodItem&>(item);
        out += std::format("{} food: nutrition={} meat={:d}\n", name, food.getNutrition(), food.isMeat());
    }
    if (item.isArmor()) {
        const ArmorItem& armor = static_cast<const ArmorItem&>(item);
        out += std::format(
            "{} armor: slot={} defense={} model={} tier={} health={}\n", name, armor.slot, armor.defense,
            armor.modelIndex, armor.armorType.tier, armor.armorType.getHealthForSlot(armor.slot)
        );
    }
}

std::string describeItems() {
    std::string out;
    for (int id = 1; id < Item::MAX_ITEMS; ++id) {
        Item* item = Item::items[id];
        if (!item) continue;
        const std::string name = lineName(id, item->getDescriptionId());
        addBasics(out, name, *item);
        addValuesByData(out, name, *item);
        addMining(out, name, *item);
        addFoodAndArmor(out, name, *item);
    }
    return out;
}

} // namespace

TEST_CASE("Every block keeps its properties") {
    MobArena arena;
    // Blocks are set without what they do when placed or removed
    arena.level.isClientSide = true;
    checkGolden("tiles", describeTiles(arena.level));
}

TEST_CASE("Every item keeps its properties") {
    initWorldStatics();
    checkGolden("items", describeItems());
}
