#include "MobArena.h"

#include "TestWorld.h"
#include "world/Difficulty.h"
#include "world/entity/item/ItemEntity.h"
#include "world/entity/player/Inventory.h"
#include "world/entity/player/Player.h"
#include "world/level/LevelConstants.h"
#include "world/level/LevelSettings.h"
#include "world/level/chunk/LevelChunk.h"
#include "world/level/tile/Tile.h"

LevelChunk* ArenaStorage::Chunks::load(Level* level, int x, int z) {
    unsigned char* tiles = new unsigned char[CHUNK_BLOCK_COUNT]();
    for (int column = 0; column < CHUNK_COLUMNS; ++column)
        tiles[column * Level::DEPTH + Floor - 1] = (unsigned char)Tile::rock->id;
    LevelChunk* chunk = new LevelChunk(level, tiles, x, z);
    chunk->terrainPopulated = true;
    chunk->recalcHeightmap();
    return chunk;
}

MobArena::Statics::Statics() {
    initWorldStatics();
}

MobArena::MobArena(long time)
    : level(&storage, "arena", LevelSettings(1, GameType::Survival), SharedConstants::GeneratorVersion) {
    level.raknetInstance = &network;
    level.difficulty = Difficulty::NORMAL;
    for (int x = 0; x < CHUNK_CACHE_WIDTH; ++x)
        for (int z = 0; z < CHUNK_CACHE_WIDTH; ++z)
            level.getChunk(x, z);
    level.setTime(time);
    level.tick(); // Sets the light of the sky
}

Player* MobArena::addPlayer(float x, float z) {
    Player* player = add(new Player(&level, false), x, z);
    player->abilities.invulnerable = true;
    return player;
}

void MobArena::removePlayer(Player* player) {
    player->reallyRemoveIfPlayer = true;
    level.removeEntity(player);
}

void MobArena::fill(int x0, int y0, int z0, int x1, int y1, int z1, int tile) {
    for (int x = x0; x < x1; ++x)
        for (int z = z0; z < z1; ++z)
            for (int y = y0; y < y1; ++y)
                level.setTileNoUpdate(x, y, z, tile);
}

void MobArena::tick(int ticks) {
    for (int i = 0; i < ticks; ++i)
        level.tickEntities();
}

bool MobArena::has(const Entity* entity) {
    for (const Entity* e : level.getAllEntities())
        if (e == entity) return !e->removed;
    return false;
}

int MobArena::countDrops(const Item* item) {
    int count = 0;
    for (Entity* e : level.getAllEntities())
        if (e->isItemEntity() && !e->removed && ((ItemEntity*)e)->item.id == item->id) ++count;
    return count;
}

std::vector<ItemInstance> MobArena::takeDrops() {
    std::vector<ItemInstance> drops;
    for (Entity* e : level.getAllEntities()) {
        if (!e->isItemEntity() || e->removed) continue;
        drops.push_back(((ItemEntity*)e)->item);
        e->remove();
    }
    return drops;
}

int countOf(const std::vector<ItemInstance>& items, const Item* item) {
    int count = 0;
    for (const ItemInstance& stack : items)
        if (stack.id == item->id) count += stack.count;
    return count;
}

DamageSource hitBy(Entity* attacker) {
    return DamageSource(DamageCause::EntityAttack, attacker);
}

ItemInstance* putInHand(Player* player, const ItemInstance& item) {
    ItemInstance copy(item);
    player->inventory->replaceSlot(Inventory::MAX_SELECTION_SIZE, &copy);
    player->inventory->linkSlot(player->inventory->selected, Inventory::MAX_SELECTION_SIZE, false);
    return player->inventory->getSelected();
}

EffectCounter::EffectCounter(Level& level, const std::string& name) : count(0), level(level), name(name) {
    level.addListener(this);
}

EffectCounter::~EffectCounter() {
    level.removeListener(this);
}

void EffectCounter::addParticle(
    const std::string& name, float x, float y, float z, float xa, float ya, float za, int data
) {
    if (name == this->name) ++count;
}

void EffectCounter::playSound(const std::string& name, float x, float y, float z, float volume, float pitch) {
    if (name == this->name) ++count;
}
