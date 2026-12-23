#ifndef NET_MINECRAFT_WORLD_LEVEL_CHUNK__ChunkCache_H__
#define NET_MINECRAFT_WORLD_LEVEL_CHUNK__ChunkCache_H__

//package net.minecraft.world.level.chunk;

#include "ChunkSource.h"
#include "storage/ChunkStorage.h"
#include "EmptyLevelChunk.h"
#include "../Level.h"
#include "../LevelConstants.h"

class ChunkCache : public ChunkSource
{
    //static const int CHUNK_CACHE_WIDTH = CHUNK_CACHE_WIDTH; // WAS 32;
    static constexpr int MAX_SAVES = 2;

public:
    ChunkCache(Level* level_, ChunkStorage* storage_, ChunkSource* source_)
        : source(source_), storage(storage_), level(level_) {
        isChunkCache = true;
        //emptyChunk = new EmptyLevelChunk(level_, emptyChunkBlocks, 0, 0);
        emptyChunk = new EmptyLevelChunk(level_, nullptr, 0, 0);
        memset(chunks, 0, sizeof(LevelChunk*) * CHUNK_CACHE_WIDTH * CHUNK_CACHE_WIDTH);
    }

    ~ChunkCache() override {
        delete source;
        delete emptyChunk;

        for (int i = 0; i < CHUNK_CACHE_WIDTH * CHUNK_CACHE_WIDTH; i++) {
            if (chunks[i]) {
                chunks[i]->deleteBlockData();
                delete chunks[i];
            }
        }
    }

    bool fits(int x, int z) { return (x >= 0 && z >= 0 && x < CHUNK_CACHE_WIDTH && z < CHUNK_CACHE_WIDTH); }

    bool hasChunk(int x, int z) override {
        // with a fixed world size, chunks outside the fitting area are always available (emptyChunks)
        if (!fits(x, z)) return true;

        if (x == xLast && z == zLast && last != nullptr) {
            return true;
        }
        int xs = x & (CHUNK_CACHE_WIDTH - 1);
        int zs = z & (CHUNK_CACHE_WIDTH - 1);
        int slot = xs + zs * CHUNK_CACHE_WIDTH;
        return chunks[slot] != nullptr && (chunks[slot] == emptyChunk || chunks[slot]->isAt(x, z));
    }

    LevelChunk* create(int x, int z) override { return getChunk(x, z); }

    LevelChunk* getChunk(int x, int z) override {
        //static Stopwatch sw;
        //sw.start();

        if (x == xLast && z == zLast && last != nullptr) {
            return last;
        }
        if (!fits(x, z)) return emptyChunk;
        //if (!level->isFindingSpawn && !fits(x, z)) return emptyChunk;
        int xs = x & (CHUNK_CACHE_WIDTH - 1);
        int zs = z & (CHUNK_CACHE_WIDTH - 1);
        int slot = xs + zs * CHUNK_CACHE_WIDTH;
        if (!hasChunk(x, z)) {
            if (chunks[slot] != nullptr) {
                chunks[slot]->unload();
                save(chunks[slot]);
                saveEntities(chunks[slot]);
            }

            LevelChunk* newChunk = load(x, z);
            if (newChunk == nullptr) {
                if (source == nullptr) {
                    newChunk = emptyChunk;
                } else {
                    newChunk = source->getChunk(x, z);
                }
            }
            chunks[slot] = newChunk;
            if (newChunk != emptyChunk) level->lightEngine.chunkAdded(newChunk);

            if (chunks[slot] != nullptr) {
                chunks[slot]->load();
            }

            if (!chunks[slot]->terrainPopulated && hasChunk(x + 1, z + 1) && hasChunk(x, z + 1) && hasChunk(x + 1, z))
                postProcess(this, x, z);
            if (hasChunk(x - 1, z) && !getChunk(x - 1, z)->terrainPopulated && hasChunk(x - 1, z + 1) &&
                hasChunk(x, z + 1) && hasChunk(x - 1, z))
                postProcess(this, x - 1, z);
            if (hasChunk(x, z - 1) && !getChunk(x, z - 1)->terrainPopulated && hasChunk(x + 1, z - 1) &&
                hasChunk(x, z - 1) && hasChunk(x + 1, z))
                postProcess(this, x, z - 1);
            if (hasChunk(x - 1, z - 1) && !getChunk(x - 1, z - 1)->terrainPopulated && hasChunk(x - 1, z - 1) &&
                hasChunk(x, z - 1) && hasChunk(x - 1, z))
                postProcess(this, x - 1, z - 1);
        }
        xLast = x;
        zLast = z;
        last = chunks[slot];

        //sw.stop();
        //sw.printEvery(500000, "ChunkCache::load: ");

        return chunks[slot];
    }

    Biome::MobList getMobsAt(const MobCategory& mobCategory, int x, int y, int z) override {
        return source->getMobsAt(mobCategory, x, y, z);
    }

    void postProcess(ChunkSource* parent, int x, int z) override {
        if (!fits(x, z)) return;
        LevelChunk* chunk = getChunk(x, z);
        if (!chunk->terrainPopulated) {
            chunk->terrainPopulated = true;
            if (source != nullptr && !isNextToSaved(x, z)) {
                source->postProcess(parent, x, z);
                chunk->clearUpdateMap();
            }
        }
    }

    //bool save(bool force, ProgressListener progressListener) {
    //    int saves = 0;
    //    int count = 0;
    //    if (progressListener != NULL) {
    //        for (int i = 0; i < chunks.length; i++) {
    //            if (chunks[i] != NULL && chunks[i].shouldSave(force)) {
    //                count++;
    //            }
    //        }
    //    }
    //    int cc = 0;
    //    for (int i = 0; i < chunks.length; i++) {
    //        if (chunks[i] != NULL) {
    //            if (force && !chunks[i].dontSave) saveEntities(chunks[i]);
    //            if (chunks[i].shouldSave(force)) {
    //                save(chunks[i]);
    //                chunks[i].unsaved = false;
    //                if (++saves == MAX_SAVES && !force) return false;
    //                if (progressListener != NULL) {
    //                    if (++cc % 10 == 0) {
    //                        progressListener.progressStagePercentage(cc * 100 / count);
    //                    }
    //                }
    //            }
    //        }
    //    }

    //    if (force) {
    //        if (storage == NULL) return true;
    //        storage.flush();
    //    }
    //    return true;
    //}

    bool tick() override {
        if (storage != nullptr) storage->tick();
        return source->tick();
    }

    bool shouldSave() override { return true; }

    std::string gatherStats() override { return "ChunkCache: 1024"; }

    void saveAll(bool onlyUnsaved) override {
        if (storage != nullptr) {
            std::vector<LevelChunk*> chunks;
            for (int z = 0; z < CHUNK_CACHE_WIDTH; ++z)
                for (int x = 0; x < CHUNK_CACHE_WIDTH; ++x) {
                    LevelChunk* chunk = level->getChunk(x, z);
                    if (!onlyUnsaved || chunk->shouldSave(false)) chunks.push_back(chunk);
                }
            storage->saveAll(level, chunks);
        }
    }

private:
    // The decoration of a chunk reaches into these, and what is saved must not change
    bool isNextToSaved(int x, int z) {
        return getChunk(x + 1, z)->createdFromSave || getChunk(x, z + 1)->createdFromSave ||
               getChunk(x + 1, z + 1)->createdFromSave;
    }

    LevelChunk* load(int x, int z) {
        if (storage == nullptr) return emptyChunk;
        if (x < 0 || x >= CHUNK_CACHE_WIDTH || z < 0 || z >= CHUNK_CACHE_WIDTH) {
            return emptyChunk;
        }
        //try {
        LevelChunk* levelChunk = storage->load(level, x, z);
        if (levelChunk != nullptr) {
            levelChunk->lastSaveTime = level->getTime();
        }
        return levelChunk;
        //} catch (Exception e) {
        //    e.printStackTrace();
        //    return emptyChunk;
        //}
    }

    void saveEntities(LevelChunk* levelChunk) {
        if (storage == nullptr) return;
        //try {
        storage->saveEntities(level, levelChunk);
        //} catch (Error e) {
        //    e.printStackTrace();
        //}
    }

    void save(LevelChunk* levelChunk) {
        if (storage == nullptr) return;
        //try {
        levelChunk->lastSaveTime = level->getTime();
        storage->save(level, levelChunk);
        //} catch (IOException e) {
        //    e.printStackTrace();
        //}
    }

public:
    int xLast = -999999999;
    int zLast = -999999999;

private:
    //unsigned char emptyChunkBlocks[LevelChunk::ChunkBlockCount];
    LevelChunk* emptyChunk;
    ChunkSource* source;
    ChunkStorage* storage;
    LevelChunk* chunks[CHUNK_CACHE_WIDTH * CHUNK_CACHE_WIDTH];
    Level* level;

    LevelChunk* last = nullptr;
};

#endif /*NET_MINECRAFT_WORLD_LEVEL_CHUNK__ChunkCache_H__*/
