#include <doctest/doctest.h>

#include <cstdint>
#include <filesystem>
#include <string>
#include <vector>

#include "Damage.h"
#include "MobArena.h"
#include "world/item/Item.h"
#include "world/item/ItemInstance.h"
#include "world/level/storage/ExternalFileLevelStorage.h"
#include "world/level/tile/Tile.h"
#include "world/level/tile/entity/ChestTileEntity.h"

namespace {

const std::string Folder = "./entities-dat-test";
const std::string EntitiesDat = Folder + "/entities.dat";
// A signature of 4 bytes comes first
constexpr std::size_t TagsAt = 12;

struct EmptyFolder {
    EmptyFolder() { std::filesystem::remove_all(Folder); }
    ~EmptyFolder() { std::filesystem::remove_all(Folder); }
};

// A level with four chests and the folder where it is saved
class World
{
public:
    World() {
        for (int chest = 0; chest < 4; ++chest)
            arena.level.setTile(xOf(chest), Floor, Z, Tile::chest->id);
    }

    void save(int itemsInChest) {
        for (int chest = 0; chest < 4; ++chest) {
            ItemInstance items(Item::coal, itemsInChest);
            get(chest)->setItem(0, &items);
        }
        storage.saveEntities(&arena.level, nullptr);
    }

    // The number of items in every chest after a restart
    std::string load() {
        for (int chest = 0; chest < 4; ++chest)
            arena.level.removeTileEntity(xOf(chest), Floor, Z);
        storage.loadEntities(&arena.level, nullptr);

        std::string items;
        for (int chest = 0; chest < 4; ++chest) {
            const ItemInstance* item = get(chest)->getItem(0);
            items += std::to_string(item ? item->count : 0);
        }
        return items;
    }

private:
    static constexpr int Z = 128;
    // Chests side by side would be one
    static int xOf(int chest) { return 120 + 2 * chest; }
    ChestTileEntity* get(int chest) {
        return static_cast<ChestTileEntity*>(arena.level.getTileEntity(xOf(chest), Floor, Z));
    }

    EmptyFolder folder;
    MobArena arena;
    ExternalFileLevelStorage storage{"entities-dat-test", Folder};
};

} // namespace

TEST_CASE("The backup is read instead of a missing or damaged entities.dat") {
    World world;
    CHECK(world.load() == "0000");
    for (const Damage& damage : Damages) {
        CAPTURE(damage.what);
        world.save(1);
        world.save(2);
        CHECK(world.load() == "2222");
        damageFile(EntitiesDat, TagsAt, damage);
        CHECK(world.load() == "1111");
    }
    std::filesystem::remove(EntitiesDat);
    CHECK(world.load() == "1111");
}

TEST_CASE("A damaged entities.dat does not become the backup") {
    World world;
    for (const Damage& damage : Damages) {
        CAPTURE(damage.what);
        world.save(1);
        world.save(2);
        damageFile(EntitiesDat, TagsAt, damage);
        world.save(3);
        CHECK(world.load() == "3333");
        std::filesystem::remove(EntitiesDat);
        CHECK(world.load() == "1111");
    }
}

TEST_CASE("A cut entities.dat without a backup keeps what is before the cut") {
    World world;
    world.save(1);
    std::vector<std::string> loaded;
    // The tag of a chest is longer than a step
    constexpr int Step = 10;
    for (std::uintmax_t size = std::filesystem::file_size(EntitiesDat) - 1; size > Step; size -= Step) {
        std::filesystem::resize_file(EntitiesDat, size);
        const std::string items = world.load();
        if (loaded.empty() || loaded.back() != items) loaded.push_back(items);
    }
    CHECK(loaded == std::vector<std::string>{"1111", "1110", "1100", "1000", "0000"});
}

#ifdef __linux__
TEST_CASE("A full disk leaves the saved entities.dat and its backup") {
    World world;
    world.save(1);
    world.save(2);
    // Writing to this device fails as on a full disk
    std::filesystem::create_symlink("/dev/full", Folder + "/entities.dat_new");
    world.save(3);
    CHECK(world.load() == "2222");
    std::filesystem::remove(EntitiesDat);
    CHECK(world.load() == "1111");
}
#endif
