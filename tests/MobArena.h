#ifndef PEWIKU_TESTS_MOBARENA_H
#define PEWIKU_TESTS_MOBARENA_H

#include <string>
#include <vector>

#include "SharedConstants.h"
#include "nbt/CompoundTag.h"
#include "network/RakNetInstance.h"
#include "server/ServerLevel.h"
#include "world/entity/DamageSource.h"
#include "world/entity/EntityTypes.h"
#include "world/item/ItemInstance.h"
#include "world/level/LevelListener.h"
#include "world/level/storage/MemoryLevelStorage.h"

class Item;
class Player;

// The lowest free layer of a MobArena
const int Floor = 110;
const long Noon = 6000;
const long Midnight = 14400;
// More than any mob can take
const int DeadlyDamage = 1000;

// Every chunk is a stone floor in the air, so a level is ready without generating terrain
class ArenaStorage : public MemoryLevelStorage {
public:
    ChunkStorage* createChunkStorage(Dimension* dimension) override { return &chunks; }

private:
    class Chunks : public ChunkStorage {
    public:
        LevelChunk* load(Level* level, int x, int z) override;
    };

    Chunks chunks;
};

// A survival level on normal difficulty: a wide stone floor and no mobs
class MobArena {
    struct Statics {
        Statics();
    };
    // Set up before the level
    Statics statics;

public:
    explicit MobArena(long time = Midnight);
    MobArena(const MobArena&) = delete;

    template <class T> T* add(T* entity, float x, float y, float z) {
        entity->moveTo(x, y, z, 0, 0);
        level.addEntity(entity);
        return entity;
    }
    template <class T> T* add(T* entity, float x, float z) { return add(entity, x, (float)Floor, z); }

    // Mobs neither go for it nor harm it
    Player* addPlayer(float x, float z);
    void removePlayer(Player* player);

    // Saves the entity and puts what loads from it in its place, as a restart does
    template <class T> T* reload(T* entity) {
        CompoundTag tag;
        entity->saveWithoutId(&tag);
        entity->remove();
        T* loaded = new T(&level);
        loaded->load(&tag);
        tag.deleteChildren();
        level.addEntity(loaded);
        return loaded;
    }

    // Up to x1, y1 and z1, which are left out
    void fill(int x0, int y0, int z0, int x1, int y1, int z1, int tile);
    void tick(int ticks);

    // Compares only the address, so the entity may be gone
    bool has(const Entity* entity);
    int countDrops(const Item* item);
    std::vector<ItemInstance> takeDrops();

    ArenaStorage storage;
    RakNetInstance network;
    ServerLevel level;
};

int countOf(const std::vector<ItemInstance>& items, const Item* item);

DamageSource hitBy(Entity* attacker);

ItemInstance* putInHand(Player* player, const ItemInstance& item);

// Counts the sounds and the particles of one name
class EffectCounter : public LevelListener {
public:
    EffectCounter(Level& level, const std::string& name);
    ~EffectCounter() override;

    using LevelListener::addParticle;
    void addParticle(const std::string& name, float x, float y, float z, float xa, float ya, float za, int data) override;
    void playSound(const std::string& name, float x, float y, float z, float volume, float pitch) override;

    int count;

private:
    Level& level;
    const std::string name;
};

#endif
