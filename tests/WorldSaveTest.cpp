#include <doctest/doctest.h>

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <filesystem>
#include <memory>
#include <string>
#include <utility>
#include <vector>

#include "Golden.h"
#include "Hash.h"
#include "SharedConstants.h"
#include "TestWorld.h"
#include "network/RakNetInstance.h"
#include "server/ServerLevel.h"
#include "world/entity/animal/Animal.h"
#include "world/entity/animal/Chicken.h"
#include "world/entity/item/ItemEntity.h"
#include "world/entity/monster/Zombie.h"
#include "world/entity/player/Inventory.h"
#include "world/entity/player/Player.h"
#include "world/item/Item.h"
#include "world/item/ItemInstance.h"
#include "world/level/LevelConstants.h"
#include "world/level/LevelSettings.h"
#include "world/level/chunk/ChunkSource.h"
#include "world/level/chunk/LevelChunk.h"
#include "world/level/storage/ExternalFileLevelStorage.h"
#include "world/level/storage/LevelData.h"
#include "world/level/storage/RegionFile.h"
#include "world/level/tile/Tile.h"
#include "world/level/tile/entity/ChestTileEntity.h"
#include "world/level/tile/entity/FurnaceTileEntity.h"
#include "world/level/tile/entity/SignTileEntity.h"

namespace {

const char* const Name = "world-save-test";
const char* const Folder = "./world-save-test";
const long Seed = -987654321;
// A free place above the ground
const int X = 128, Y = 110, Z = 128;

class LocalTestPlayer : public Player
{
public:
    explicit LocalTestPlayer(Level* level) : Player(level, false) {
        // A debug build gives test items
        inventory->clearInventory();
        inventory->setHotbar({});
    }
    bool isLocalPlayer() const override { return true; }
};

struct World {
    explicit World(const LevelSettings& settings)
        : storage(Name, Folder), level(&storage, Name, settings, SharedConstants::GeneratorVersion) {
        level.raknetInstance = &nobody;
    }

    ExternalFileLevelStorage storage;
    IRakNetInstance nobody;
    ServerLevel level;
};

template <class T> T* place(Level& level, int x, int tile) {
    REQUIRE(level.isEmptyTile(x, Y, Z));
    level.setTile(x, Y - 1, Z, Tile::rock->id);
    level.setTile(x, Y, Z, tile);
    T* entity = static_cast<T*>(level.getTileEntity(x, Y, Z));
    REQUIRE(entity);
    return entity;
}

void addTileEntities(Level& level) {
    ItemInstance coal(Item::coal, 3), pickaxe(Item::pickAxe_iron, 1, 7), ore(Tile::ironOre, 2);

    ChestTileEntity* chest = place<ChestTileEntity>(level, X, Tile::chest->id);
    chest->setItem(0, &coal);
    chest->setItem(26, &pickaxe);

    FurnaceTileEntity* furnace = place<FurnaceTileEntity>(level, X + 2, Tile::furnace->id);
    furnace->setItem(FurnaceTileEntity::SLOT_INGREDIENT, &ore);
    furnace->setItem(FurnaceTileEntity::SLOT_FUEL, &coal);
    furnace->litTime = 100;
    furnace->tickCount = 50;

    SignTileEntity* sign = place<SignTileEntity>(level, X + 4, Tile::sign->id);
    sign->messages[0] = "Pewiku";
    sign->messages[3] = "\xD0\x9C\xD0\xB8\xD1\x80";
}

void addEntities(Level& level) {
    ItemEntity* item = new ItemEntity(&level, X + 0.5f, Y, Z + 2.5f, ItemInstance(Item::ironIngot, 5));
    item->moveTo(item->x, item->y, item->z, 90, 0);
    item->xd = item->zd = 0.25f;
    level.addEntity(item);

    Chicken* chicken = new Chicken(&level);
    Zombie* zombie = new Zombie(&level);
    chicken->moveTo(X + 2.5f, Y, Z + 2.5f, 45, 0);
    zombie->moveTo(X + 2.5f, Y, Z + 2.5f, 45, 0);
    level.addEntity(chicken);
    level.addEntity(zombie);
    zombie->startRiding(*chicken);
}

void addPlayer(Level& level) {
    LocalTestPlayer* player = new LocalTestPlayer(&level);
    player->moveTo(X + 0.5f, Y + 5, Z + 4.5f, 180, 30);
    player->health = 13;
    ItemInstance sword(Item::sword_iron, 1, 20), bread(Item::bread, 4);
    player->inventory->add(&sword);
    player->inventory->add(&bread);
    level.addEntity(player);
}

// Which animals of the generator are babies depends on the worlds that the program has made before
void growUp(Level& level) {
    for (Entity* animal : level.getAllEntities())
        static_cast<Animal*>(animal)->setAge(0);
}

// The end of Minecraft::prepareLevel for a new level
void save(Level& level) {
    level.saveLevelData();
    level.getChunkSource()->saveAll(false);
    level.saveGame();
}

// Minecraft::prepareLevel for a saved level, then its player
void load(Level& level) {
    for (int x = 8; x < LEVEL_WIDTH; x += CHUNK_WIDTH) {
        for (int z = 8; z < LEVEL_DEPTH; z += CHUNK_DEPTH) {
            level.getTile(x, 64, z);
            if (!level.getChunkAt(x, z)->createdFromSave) level.updateLights();
        }
    }
    level.updateLights();
    level.markGeneratedChunks();
    level.loadEntities();
    level.loadPlayer(new LocalTestPlayer(&level), true);
}

std::string pathOf(const char* file) {
    return std::string(Folder) + "/" + file;
}

// "<name> <size> <hash>" for every file. Only the time of the save differs between two runs, so it becomes 0.
std::string savedFiles() {
    std::string text;
    for (const char* name : {"level.dat", "entities.dat", "chunks.dat"}) {
        std::string bytes;
        REQUIRE_MESSAGE(readFile(pathOf(name), bytes), name);
        const std::string field = "LastPlayed";
        const std::size_t at = bytes.find(field);
        if (at != std::string::npos) bytes.replace(at + field.size(), sizeof(std::int64_t), sizeof(std::int64_t), '\0');

        Hash hash;
        hash.add(bytes.data(), bytes.size());
        text += std::string(name) + " " + std::to_string(bytes.size()) + " " + hash.hex() + "\n";
    }
    return text;
}

void removeFiles() {
    for (const char* name : {"level.dat", "level.dat_old", "entities.dat", "entities.dat_old", "chunks.dat"})
        std::remove(pathOf(name).c_str());
}

constexpr int ChunkCount = CHUNK_CACHE_WIDTH * CHUNK_CACHE_WIDTH;

LevelChunk* chunkAt(Level& level, int number) {
    return level.getChunk(number % CHUNK_CACHE_WIDTH, number / CHUNK_CACHE_WIDTH);
}

std::vector<std::string> tilesOfChunks(Level& level) {
    std::vector<std::string> tiles;
    for (int i = 0; i < ChunkCount; ++i) {
        LevelChunk* chunk = chunkAt(level, i);
        Hash hash;
        hash.add(chunk->getBlockData(), CHUNK_BLOCK_COUNT);
        hash.add(chunk->data.data, chunk->data.length);
        tiles.push_back(hash.hex());
    }
    return tiles;
}

// Where the file has a chunk: after the table and the chunks before it, 21 sectors each
std::uintmax_t placeInFile(int number) {
    return (1 + number * 21) * 4096;
}

} // namespace

TEST_CASE("A saved world matches its golden file and loads back the same") {
    initWorldStatics();
    removeFiles();

    std::string tiles;
    {
        const std::unique_ptr<World> world(new World(LevelSettings(Seed, GameType::Survival)));
        REQUIRE(world->level.isNew());
        generateWorld(world->level);
        growUp(world->level);
        addTileEntities(world->level);
        addEntities(world->level);
        addPlayer(world->level);
        world->level.updateLights();
        tiles = worldHashes(world->level);
        save(world->level);
    }
    const std::string files = savedFiles();
    bool same = checkGolden("saved-world", files);

    {
        // The seed and the game type are those of the file
        const std::unique_ptr<World> world(new World(LevelSettings(1, GameType::Creative)));
        REQUIRE_FALSE(world->level.isNew());
        load(world->level);
        const bool sameTiles = worldHashes(world->level) == tiles;
        CHECK_MESSAGE(sameTiles, "the loaded tiles or their light differ");
        same &= sameTiles;
        save(world->level);
    }
    const std::string filesAgain = savedFiles();
    CHECK(filesAgain == files);

    // The files of a failed test stay for a look
    if (same && filesAgain == files) removeFiles();
}

TEST_CASE("A chunk without light is loaded") {
    initWorldStatics();
    removeFiles();
    {
        World world(LevelSettings(Seed, GameType::Survival));
        world.level.saveGame();

        std::vector<unsigned char> bytes(CHUNK_BLOCK_COUNT, static_cast<unsigned char>(Tile::rock->id));
        bytes.resize(bytes.size() + CHUNK_BLOCK_COUNT / 2);
        bytes.resize(bytes.size() + CHUNK_COLUMNS, 0x5a);
        RakNet::BitStream stream(bytes.data(), static_cast<unsigned int>(bytes.size()), false);
        RegionFile file(Folder);
        REQUIRE(file.open());
        REQUIRE(file.writeChunk(5, 6, stream));
    }
    {
        World world(LevelSettings(1, GameType::Creative));
        LevelChunk* chunk = world.level.getChunk(5, 6);
        CHECK(chunk->createdFromSave);
        const unsigned char *blocks = chunk->getBlockData(), *updateMap = chunk->updateMap;
        CHECK(std::count(blocks, blocks + CHUNK_BLOCK_COUNT, Tile::rock->id) == CHUNK_BLOCK_COUNT);
        CHECK(std::count(updateMap, updateMap + CHUNK_COLUMNS, 0x5a) == CHUNK_COLUMNS);
    }
    removeFiles();
}

TEST_CASE("A world whose chunks cannot be read keeps its files") {
    initWorldStatics();
    removeFiles();
    {
        World world(LevelSettings(Seed, GameType::Survival));
        addTileEntities(world.level);
        world.storage.save(&world.level, world.level.getChunkAt(X, Z));
        world.level.saveGame();
    }
    const std::string files = savedFiles();

    // A folder cannot be opened, like a file that another program keeps to itself
    const std::string chunks = pathOf("chunks.dat"), hidden = pathOf("chunks.tmp");
    std::filesystem::rename(chunks, hidden);
    std::filesystem::create_directory(chunks);
    {
        World world(LevelSettings(1, GameType::Creative));
        REQUIRE_FALSE(world.level.isNew());
        LevelChunk* chunk = world.level.getChunkAt(X, Z);
        REQUIRE_FALSE(chunk->createdFromSave);

        std::filesystem::remove(chunks);
        std::filesystem::rename(hidden, chunks);
        world.storage.save(&world.level, chunk);
        world.level.saveGame();
    }
    CHECK(savedFiles() == files);
    removeFiles();
}

TEST_CASE("The decoration of a generated chunk leaves the saved ones as they are") {
    initWorldStatics();
    removeFiles();
    const auto isStone = [](LevelChunk* chunk) {
        const unsigned char* blocks = chunk->getBlockData();
        return std::count(blocks, blocks + CHUNK_BLOCK_COUNT, Tile::rock->id) == CHUNK_BLOCK_COUNT;
    };
    {
        // The chunks that the decoration of 5, 5 reaches, with room for its ores
        World world(LevelSettings(Seed, GameType::Survival));
        for (const auto& [x, z] : {std::pair(6, 5), std::pair(5, 6), std::pair(6, 6)}) {
            LevelChunk* chunk = world.level.getChunk(x, z);
            std::fill_n(chunk->getBlockData(), CHUNK_BLOCK_COUNT, static_cast<unsigned char>(Tile::rock->id));
            world.storage.save(&world.level, chunk);
        }
        world.level.saveGame();
    }
    {
        World world(LevelSettings(1, GameType::Creative));
        for (int x : {5, 6})
            for (int z : {5, 6})
                CHECK(world.level.getChunk(x, z)->createdFromSave == (x + z > 10));
        CHECK(world.level.getChunk(5, 5)->terrainPopulated);
        CHECK(isStone(world.level.getChunk(6, 5)));
        CHECK(isStone(world.level.getChunk(5, 6)));
        CHECK(isStone(world.level.getChunk(6, 6)));
    }
    removeFiles();
}

TEST_CASE("Tile entities whose chunk is lost are not loaded") {
    initWorldStatics();
    removeFiles();
    {
        World world(LevelSettings(Seed, GameType::Survival));
        addTileEntities(world.level);
        REQUIRE(world.level.tileEntities.size() == 3);
        world.level.saveGame();
    }
    {
        World world(LevelSettings(1, GameType::Creative));
        REQUIRE(world.level.isEmptyTile(X, Y, Z));
        world.level.loadEntities();
        CHECK(world.level.tileEntities.empty());
    }
    removeFiles();
}

TEST_CASE("The chunks that a cut file has lost are generated again") {
    initWorldStatics();
    removeFiles();

    const int firstLost = 8 * CHUNK_CACHE_WIDTH + 3;
    std::vector<std::string> tiles;
    {
        const std::unique_ptr<World> world(new World(LevelSettings(Seed, GameType::Survival)));
        generateWorld(world->level);
        save(world->level);
        tiles = tilesOfChunks(world->level);
    }
    std::filesystem::resize_file(pathOf("chunks.dat"), placeInFile(firstLost) + 1000);
    {
        const std::unique_ptr<World> world(new World(LevelSettings(1, GameType::Creative)));
        load(world->level);
        const std::vector<std::string> loaded = tilesOfChunks(world->level);
        for (int i = 0; i < ChunkCount; ++i) {
            CAPTURE(i);
            const LevelChunk* chunk = chunkAt(world->level, i);
            REQUIRE(chunk->createdFromSave == (i < firstLost));
            REQUIRE(chunk->unsaved == (i >= firstLost));
            REQUIRE(
                std::count(chunk->updateMap, chunk->updateMap + CHUNK_COLUMNS, 0xff) ==
                (i < firstLost ? 0 : CHUNK_COLUMNS)
            );
            // The ones next to the cut lack the decoration that came from the whole chunks
            if (i < firstLost || i >= firstLost + 2 * CHUNK_CACHE_WIDTH) REQUIRE(loaded[i] == tiles[i]);
        }
        tiles = loaded;
        world->level.getChunkSource()->saveAll(true);
    }
    // Each in its old place
    CHECK(std::filesystem::file_size(pathOf("chunks.dat")) <= placeInFile(ChunkCount));
    {
        const std::unique_ptr<World> world(new World(LevelSettings(1, GameType::Creative)));
        load(world->level);
        CHECK(tilesOfChunks(world->level) == tiles);
        for (int i = 0; i < ChunkCount; ++i)
            REQUIRE(chunkAt(world->level, i)->createdFromSave);
    }
    removeFiles();
}
