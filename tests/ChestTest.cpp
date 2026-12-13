#include <doctest/doctest.h>

#include <memory>

#include "SharedConstants.h"
#include "TestWorld.h"
#include "nbt/CompoundTag.h"
#include "network/packet/EntityDataPacket.h"
#include "server/ServerLevel.h"
#include "world/Facing.h"
#include "world/entity/player/Player.h"
#include "world/item/Item.h"
#include "world/item/ItemInstance.h"
#include "world/level/LevelSettings.h"
#include "world/level/chunk/LevelChunk.h"
#include "world/level/storage/MemoryLevelStorage.h"
#include "world/level/tile/FurnaceTile.h"
#include "world/level/tile/Tile.h"
#include "world/level/tile/entity/ChestTileEntity.h"

namespace {

const int X = 128, Y = 100, Z = 128;

class Visitor : public Player {
public:
    explicit Visitor(Level* level) : Player(level, false) {}
    void openContainer(ChestTileEntity* chest) override { opened = chest; }

    ChestTileEntity* opened = nullptr;
};

struct DeleteTag {
    void operator()(Tag* tag) const {
        tag->deleteChildren();
        delete tag;
    }
};
typedef std::unique_ptr<CompoundTag, DeleteTag> OwnedTag;

struct World {
    explicit World(int gameType = GameType::Survival)
        : level(&storage, "chests", LevelSettings(1, gameType), SharedConstants::GeneratorVersion) {}

    ChestTileEntity* chestAt(int x, int z = Z) {
        TileEntity* te = level.getTileEntity(x, Y, z);
        return TileEntity::isType(te, TileEntityType::Chest) ? static_cast<ChestTileEntity*>(te) : nullptr;
    }

    ChestTileEntity* place(int x, int z, int facing) {
        level.setTile(x, Y, z, Tile::chest->id);
        level.setData(x, Y, z, facing);
        return chestAt(x, z);
    }

    MemoryLevelStorage storage;
    ServerLevel level;
};

void put(ChestTileEntity* chest, int slot, int count) {
    ItemInstance item(Tile::dirt, count);
    chest->setItem(slot, &item);
}

int countAt(ChestTileEntity* chest, int slot) {
    const ItemInstance* item = chest->getItem(slot);
    return item ? item->count : 0;
}

OwnedTag saved(ChestTileEntity* chest) {
    OwnedTag tag(new CompoundTag());
    chest->save(tag.get());
    return tag;
}

void tick(ChestTileEntity* chest, int ticks) {
    for (int i = 0; i < ticks; ++i) chest->tick();
}

} // namespace

TEST_CASE("Two chests side by side make a large one") {
    initWorldStatics();
    World world;
    ChestTileEntity* first = world.place(X, Z, Facing::NORTH);
    CHECK(first->getContainerSize() == 27);
    put(first, 3, 5);

    ChestTileEntity* second = world.place(X + 1, Z, Facing::NORTH);
    REQUIRE(first->getPair() == second);
    REQUIRE(second->getPair() == first);
    // The placed one is the main half
    CHECK(second->isMain());
    CHECK_FALSE(first->isMain());

    for (ChestTileEntity* half : {first, second}) {
        CHECK(half->getContainerSize() == 54);
        CHECK(countAt(half, 27 + 3) == 5);
        CHECK(countAt(half, 3) == 0);
        CHECK(half->getItem(54) == nullptr);
    }
}

TEST_CASE("Chests that do not stand side by side stay small") {
    initWorldStatics();
    World world;
    ChestTileEntity* chest = world.place(X, Z, Facing::NORTH);

    SUBCASE("one in front of the other") { world.place(X, Z + 1, Facing::NORTH); }
    SUBCASE("other sides") { world.place(X + 1, Z, Facing::EAST); }
    SUBCASE("apart") { world.place(X + 2, Z, Facing::NORTH); }
    CHECK(chest->getPair() == nullptr);
    CHECK(chest->getContainerSize() == 27);
}

TEST_CASE("A third chest stays small") {
    initWorldStatics();
    World world;
    world.place(X, Z, Facing::WEST);
    world.place(X, Z + 1, Facing::WEST);
    ChestTileEntity* third = world.place(X, Z + 2, Facing::WEST);
    CHECK(world.chestAt(X, Z)->getPair() == world.chestAt(X, Z + 1));
    CHECK(third->getPair() == nullptr);
}

TEST_CASE("Items go over both halves of a large chest") {
    initWorldStatics();
    World world;
    ChestTileEntity* first = world.place(X, Z, Facing::SOUTH);
    ChestTileEntity* main = world.place(X - 1, Z, Facing::SOUTH);

    for (int i = 0; i < 54; ++i) {
        ItemInstance sword(Item::sword_iron, 1, 7);
        REQUIRE(main->add(&sword));
    }
    ItemInstance extra(Item::sword_iron, 1, 7);
    CHECK_FALSE(main->add(&extra));
    main->removeItem(30, 1);
    CHECK(main->getItem(30) == nullptr);
    CHECK(first->getItem(30) == nullptr);

    ItemInstance dirt(Tile::dirt, 10);
    CHECK(first->add(&dirt));
    CHECK(countAt(main, 30) == 10);
}

TEST_CASE("A broken half leaves the other with its items") {
    initWorldStatics();
    World world;
    put(world.place(X, Z, Facing::NORTH), 0, 1);
    put(world.place(X + 1, Z, Facing::NORTH), 0, 2);

    int left = X, count = 1;
    SUBCASE("the main half") {}
    SUBCASE("the second half") { left = X + 1; count = 2; }
    world.level.setTile(left == X ? X + 1 : X, Y, Z, 0);

    ChestTileEntity* chest = world.chestAt(left);
    REQUIRE(chest);
    CHECK(chest->getPair() == nullptr);
    CHECK(chest->isMain());
    CHECK(chest->getContainerSize() == 27);
    CHECK(countAt(chest, 0) == count);
}

TEST_CASE("A large chest is saved by halves") {
    initWorldStatics();
    World world;
    put(world.place(X, Z, Facing::NORTH), 26, 1);
    put(world.place(X + 1, Z, Facing::NORTH), 26, 2);
    const OwnedTag second = saved(world.chestAt(X)), main = saved(world.chestAt(X + 1));
    CHECK(main->getInt("pairx") == X);
    CHECK(main->getInt("pairz") == Z);
    CHECK_FALSE(second->contains("pairx"));

    World loaded;
    loaded.level.noNeighborUpdate = true;
    loaded.place(X, Z, Facing::NORTH)->load(second.get());
    loaded.place(X + 1, Z, Facing::NORTH)->load(main.get());
    ChestTileEntity* chest = loaded.chestAt(X + 1);
    CHECK(chest->getPair() == nullptr);

    SUBCASE("the pair is found on the first tick") {
        loaded.chestAt(X)->tick();
        chest->tick();
        CHECK(chest->getPair() == loaded.chestAt(X));
        CHECK(chest->isMain());
        CHECK(countAt(chest, 26) == 2);
        CHECK(countAt(chest, 53) == 1);
    }
    SUBCASE("a save before this tick keeps the pair") {
        CHECK(saved(chest)->getInt("pairx") == X);
    }
}

TEST_CASE("A guest sees a chest at once and learns its pair from the host") {
    initWorldStatics();
    World host, guest;
    guest.level.isClientSide = true;
    for (int x : {X, X + 1}) {
        host.place(x, Z, Facing::NORTH);
        guest.level.setTileAndData(x, Y, Z, Tile::chest->id, Facing::NORTH);
    }
    CHECK(guest.level.tileEntities.size() == 2);
    ChestTileEntity* chest = guest.chestAt(X + 1);
    CHECK(chest->getPair() == nullptr);

    for (int x : {X, X + 1}) {
        const std::unique_ptr<Packet> packet(host.chestAt(x)->getUpdatePacket());
        guest.chestAt(x)->onUpdatePacket(static_cast<EntityDataPacket&>(*packet).data);
        guest.chestAt(x)->tick();
    }
    CHECK(chest->getPair() == guest.chestAt(X));
    CHECK(chest->isMain());

    guest.level.setTileAndData(X, Y, Z, 0, 0);
    CHECK(guest.level.tileEntities.size() == 1);
    CHECK(chest->getPair() == nullptr);
}

TEST_CASE("The lid opens before the items show up") {
    initWorldStatics();
    World world;
    Visitor* player = new Visitor(&world.level);
    player->moveTo(X + 0.5f, Y + 1, Z + 0.5f, 0, 0);
    world.level.addEntity(player);
    ChestTileEntity* second = world.place(X, Z, Facing::NORTH);
    ChestTileEntity* main = world.place(X + 1, Z, Facing::NORTH);

    Tile::chest->use(&world.level, X, Y, Z, player);
    tick(main, 5);
    CHECK(main->getOpenness(1) == doctest::Approx(0.5f));
    CHECK(second->getOpenness(1) == 0);
    CHECK(player->opened == nullptr);
    main->tick();
    CHECK(player->opened == main);

    // No menu was opened here, so nobody looks inside any more
    tick(main, 20);
    CHECK(main->getOpenness(1) == 0);
}

TEST_CASE("A creative player does not see the items") {
    initWorldStatics();
    World world(GameType::Creative);
    Visitor* player = new Visitor(&world.level);
    player->moveTo(X + 0.5f, Y + 1, Z + 0.5f, 0, 0);
    world.level.addEntity(player);
    ChestTileEntity* chest = world.place(X, Z, Facing::NORTH);

    chest->openBy(player);
    tick(chest, 7);
    CHECK(player->opened == nullptr);
    CHECK(chest->getOpenness(1) > 0);
}

TEST_CASE("A block above closes the chest") {
    initWorldStatics();
    World world;
    ChestTileEntity* chest = world.place(X, Z, Facing::NORTH);
    world.place(X + 1, Z, Facing::NORTH);
    CHECK(chest->canOpen());

    SUBCASE("stone") {
        world.level.setTile(X + 1, Y + 1, Z, Tile::rock->id);
        CHECK_FALSE(chest->canOpen());
    }
    SUBCASE("a lower slab") {
        world.level.setTileAndData(X, Y + 1, Z, Tile::stoneSlabHalf->id, 0);
        CHECK_FALSE(chest->canOpen());
    }
    SUBCASE("an upper slab leaves it open") {
        world.level.setTileAndData(X, Y + 1, Z, Tile::stoneSlabHalf->id, 8);
        CHECK(chest->canOpen());
    }
    SUBCASE("another chest leaves it open") {
        world.level.setTile(X, Y + 1, Z, Tile::chest->id);
        CHECK(chest->canOpen());
    }
}

TEST_CASE("A turned block is saved") {
    initWorldStatics();
    World world;
    world.level.setTileAndData(X, Y, Z, Tile::furnace->id, Facing::EAST);
    world.level.setData(X, Y, Z, Facing::EAST);
    LevelChunk* chunk = world.level.getChunkAt(X, Z);
    chunk->unsaved = false;
    world.level.setData(X, Y, Z, Facing::EAST);
    CHECK_FALSE(chunk->unsaved);
    world.level.setData(X, Y, Z, Facing::WEST);
    CHECK(chunk->unsaved);
}

TEST_CASE("A furnace keeps its entity when it lights up") {
    initWorldStatics();
    World world;
    world.level.setTileAndData(X, Y, Z, Tile::furnace->id, Facing::EAST);
    world.level.setData(X, Y, Z, Facing::EAST);
    TileEntity* furnace = world.level.getTileEntity(X, Y, Z);
    FurnaceTile::setLit(true, &world.level, X, Y, Z);
    CHECK(world.level.getTile(X, Y, Z) == Tile::furnace_lit->id);
    CHECK(world.level.getData(X, Y, Z) == (int)Facing::EAST);
    CHECK(world.level.getTileEntity(X, Y, Z) == furnace);
    CHECK_FALSE(furnace->isRemoved());
    CHECK(world.level.tileEntities.size() == 1);
}
