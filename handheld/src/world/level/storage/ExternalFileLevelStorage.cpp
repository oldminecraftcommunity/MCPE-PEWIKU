#include "LevelData.h"
#include "RegionFile.h"
#include "ExternalFileLevelStorage.h"
#include "FolderMethods.h"
#include "../chunk/LevelChunk.h"
#include "../Level.h"
#include "../LevelConstants.h"
#include "../tile/TreeTile.h"
#include "../../entity/EntityFactory.h"
#include "../../../nbt/NbtIo.h"
#include <raknet/GetTime.h>
#include "../tile/entity/TileEntity.h"

constexpr int ChunkVersion_Entity = 2;

const char* const fnLevelDatOld = "level.dat_old";
const char* const fnLevelDatNew = "level.dat_new";
const char* const fnLevelDat = "level.dat";
const char* const fnPlayerDat = "player.dat";

//
// Helpers for converting old levels to newer
//
class LevelConverters
{
public:
    // Replacing old Cloth (id based) with new Cloth (data based)
    static bool v1_ClothIdToClothData(LevelChunk* c) {
        bool changed = false;
        unsigned char* blocks = c->getBlockData();
        unsigned char newTile = static_cast<unsigned char>(Tile::cloth->id);

        for (int i = 0; i < 16 * 16 * 128; ++i) {
            unsigned char oldTile = blocks[i];
            //Tile::cloth_00 to Tile::cloth_61
            if (oldTile >= 101 && oldTile <= 115) {
                int color = 0xf - (oldTile - 101);
                blocks[i] = newTile;
                c->data.set(i, color);
                changed = true;
            }
        }
        return changed;
    }

    // Replacing unavailable blocks with "Update!" blocks
    static bool ReplaceUnavailableBlocks(LevelChunk* c) {
        //int st = getTimeMs();

        bool changed = false;
        unsigned char* blocks = c->getBlockData();

        for (int i = 0; i < 16 * 16 * 128; ++i) {
            unsigned char oldTile = blocks[i];
            unsigned char newTile = static_cast<unsigned char>(Tile::transformToValidBlockId(oldTile));
            if (oldTile != newTile) {
                blocks[i] = newTile;
                changed = true;
            }
        }

        //int et = getTimeMs();
        //LOGI("time: {}\n", et - st);
        return changed;
    }

    //static bool ConvertPlayerDatToLevelDat() {
    //  return false;
    //}
};

ExternalFileLevelStorage::ExternalFileLevelStorage(const std::string& levelId, const std::string& fullPath)
    : levelId(levelId), levelPath(fullPath), guests(fullPath), loadedStorageVersion(SharedConstants::StorageVersion) {
    createFolderIfNotExists(levelPath.c_str());

    std::string datFileName = levelPath + "/" + fnLevelDat;
    std::string levelFileName = levelPath + "/" + fnPlayerDat;
    loadedLevelData = new LevelData();
    if (readLevelData(levelPath, *loadedLevelData)) {
        loadedStorageVersion = loadedLevelData->getStorageVersion();
        readPlayerData(levelFileName, *loadedLevelData);
    } else {
        delete loadedLevelData;
        loadedLevelData = nullptr;
    }
}

ExternalFileLevelStorage::~ExternalFileLevelStorage() {
    delete loadedLevelData;
}

bool ExternalFileLevelStorage::openRegionFile() {
    if (regionFile) return true;

    std::unique_ptr<RegionFile> opened = std::make_unique<RegionFile>(levelPath);
    if (!opened->open()) return false;
    regionFile = std::move(opened);
    return true;
}

// False if the file is missing or damaged. Then levelData gets what could be read
static bool readLevelFile(const std::string& path, LevelData& levelData) {
    FILE* file = fopen(path.c_str(), "rb");
    if (!file) return false;

    int version = 0, size = 0;
    const bool known = fread(&version, sizeof(version), 1, file) == 1 && fread(&size, sizeof(size), 1, file) == 1 &&
                       size > 0 && size <= getRemainingFileSize(file);
    std::vector<unsigned char> data(known ? size : 0);
    const bool complete = known && fread(data.data(), size, 1, file) == 1;
    fclose(file);
    if (!complete) return false;

    if (version == 1) {
        RakNet::BitStream bitStream(data.data(), size, false);
        levelData.v1_read(bitStream, version);
        return true;
    }
    const std::optional<CompoundTag> tag = version >= 2 ? NbtIo::read(data) : std::nullopt;
    if (!tag) return false;
    levelData.getTagData(*tag);
    // Broken tags end before this one, the last by name
    return tag->contains("Time");
}

void ExternalFileLevelStorage::saveLevelData(LevelData& levelData, std::vector<Player*>* players) {
    if (isReadOnly) return;

    levelData.setLastPlayed(getEpochTimeS());
    ExternalFileLevelStorage::saveLevelData(levelPath, levelData, players);

    if (!players) return;
    for (Player* player : *players)
        if (!player->isLocalPlayer()) savePlayer(*player);
}

void ExternalFileLevelStorage::saveLevelData(
    const std::string& levelPath, LevelData& levelData, std::vector<Player*>* players
) {
    std::string directory = levelPath + "/";
    std::string tmpFile = directory + fnLevelDatNew;
    std::string datFile = directory + fnLevelDat;
    std::string oldFile = directory + fnLevelDatOld;

    levelData.setStorageVersion(SharedConstants::StorageVersion);
    if (!writeLevelData(tmpFile, levelData, players)) return;

    // The previous save becomes the backup, unless it is damaged
    if (LevelData previous; readLevelFile(datFile, previous)) {
        remove(oldFile.c_str());
        if (rename(datFile.c_str(), oldFile.c_str())) {
            LOGE("Error@saveLevelData: Couldn't move savefile to level.dat_old\n");
            return;
        }
    }
    remove(datFile.c_str());
    // Move the new save to level.dat
    if (rename(tmpFile.c_str(), datFile.c_str())) {
        LOGE("Error@saveLevelData: Couldn't move new file to level.dat\n");
        return;
    }

    // Remove the temporary save, if the rename didn't do it
    remove(tmpFile.c_str());
}

LevelData* ExternalFileLevelStorage::prepareLevel(Level* _level) {
    level = _level;
    return loadedLevelData;
}

bool ExternalFileLevelStorage::readLevelData(const std::string& directory, LevelData& levelData) {
    const std::string datFile = directory + "/" + fnLevelDat, oldFile = directory + "/" + fnLevelDatOld;
    if (readLevelFile(datFile, levelData)) return true;

    LevelData backup;
    if (readLevelFile(oldFile, backup)) {
        LOGW("{} is damaged or missing, its backup is used\n", datFile);
        levelData = std::move(backup);
        return true;
    }

    // The chunks of such a world can still be whole
    const bool isWorld = exists(datFile.c_str()) || exists(oldFile.c_str());
    if (isWorld) LOGE("{} and its backup are damaged, the seed and the player are lost\n", datFile);
    return isWorld;
}

bool ExternalFileLevelStorage::writeLevelData(
    const std::string& datFileName, LevelData& levelData, const std::vector<Player*>* players
) {
    LOGV("Writing down level seed as: {}\n", levelData.getSeed());
    //return true;

    // Write level info
    FILE* file = fopen(datFileName.c_str(), "wb");
    if (!file) return false;

    std::vector<unsigned char> data;
    if (levelData.getStorageVersion() == 1) {
        RakNet::BitStream stream;
        levelData.v1_write(stream);
        data.assign(stream.GetData(), stream.GetData() + stream.GetNumberOfBytesUsed());
    } else {
        data = NbtIo::write(players ? levelData.createTag(*players) : levelData.createTag());
    }

    const int version = levelData.getStorageVersion(), size = static_cast<int>(data.size());
    const bool written = fwrite(&version, sizeof(version), 1, file) == 1 && fwrite(&size, sizeof(size), 1, file) == 1 &&
                         fwrite(data.data(), size, 1, file) == 1;
    // A full disk can show only here
    if (fclose(file) != 0 || !written) {
        LOGE("Could not write {}\n", datFileName);
        remove(datFileName.c_str());
        return false;
    }
    return true;
}

bool ExternalFileLevelStorage::readPlayerData(const std::string& filename, LevelData& dest) {
    FILE* fp = fopen(filename.c_str(), "rb");
    if (!fp) return false;

    do {
        int version;
        if (fread(&version, 4, 1, fp) != 1) break;

        int size;
        if (fread(&size, 4, 1, fp) != 1) break;

        if (version == 1) {
            if (fread(&dest.playerData, 1, sizeof(dest.playerData), fp) != static_cast<size_t>(size)) break;

            // Fix coordinates
            Vec3& pos = dest.playerData.pos;
            if (pos.x < 0.5f) pos.x = 0.5f;
            if (pos.z < 0.5f) pos.z = 0.5f;
            if (pos.x > (LEVEL_WIDTH - 0.5f)) pos.x = LEVEL_WIDTH - 0.5f;
            if (pos.z > (LEVEL_DEPTH - 0.5f)) pos.z = LEVEL_DEPTH - 0.5f;
            if (pos.y < 0) pos.y = 64;

            dest.playerDataVersion = version;
        }
    } while (false);

    fclose(fp);
    return true;
}

void ExternalFileLevelStorage::tick() {
    tickCount++;
    if ((tickCount % 50) == 0 && level) {
        // look for chunks that needs to be saved
        for (int z = 0; z < CHUNK_CACHE_WIDTH; z++) {
            for (int x = 0; x < CHUNK_CACHE_WIDTH; x++) {
                LevelChunk* chunk = level->getChunk(x, z);
                if (chunk && chunk->unsaved) {
                    int pos = x + z * CHUNK_CACHE_WIDTH;
                    UnsavedChunkList::iterator prev = unsavedChunkList.begin();
                    for (; prev != unsavedChunkList.end(); ++prev) {
                        if ((*prev).pos == pos) {
                            // the chunk has been modified again, so update its time
                            (*prev).addedToList = RakNet::GetTimeMS();
                            break;
                        }
                    }
                    if (prev == unsavedChunkList.end()) {
                        UnsavedLevelChunk unsaved;
                        unsaved.pos = pos;
                        unsaved.addedToList = RakNet::GetTimeMS();
                        unsaved.chunk = chunk;
                        unsavedChunkList.push_back(unsaved);
                    }
                    chunk->unsaved = false; // not actually saved, but in our working list at least
                }
            }
        }

        savePendingUnsavedChunks(2);
    }
    if (tickCount - lastSavedEntitiesTick > (60 * SharedConstants::TicksPerSecond)) {
        saveEntities(level, nullptr);
    }
}

void ExternalFileLevelStorage::save(Level* level, LevelChunk* levelChunk) {
    if (isReadOnly || !openRegionFile()) return;

    // Write chunk
    RakNet::BitStream chunkData;
    chunkData.Write((const char*)levelChunk->getBlockData(), CHUNK_BLOCK_COUNT);
    chunkData.Write((const char*)levelChunk->data.data, CHUNK_BLOCK_COUNT / 2);

    chunkData.Write((const char*)levelChunk->skyLight.data, CHUNK_BLOCK_COUNT / 2);
    chunkData.Write((const char*)levelChunk->blockLight.data, CHUNK_BLOCK_COUNT / 2);

    chunkData.Write((const char*)levelChunk->updateMap, CHUNK_COLUMNS);

    regionFile->writeChunk(levelChunk->x, levelChunk->z, chunkData);

    // Write entities

    //LOGI("Saved chunk ({}, {})\n", levelChunk->x, levelChunk->z);
}

LevelChunk* ExternalFileLevelStorage::load(Level* level, int x, int z) {
    if (isReadOnly) return nullptr;
    if (!openRegionFile()) {
        isReadOnly = loadedLevelData != nullptr;
        if (isReadOnly) LOGE("The chunks of {} could not be read, so it is not saved this time\n", levelId);
        return nullptr;
    }

    // The same parts as in save(), but the oldest chunks have no light
    constexpr int LightSize = CHUNK_BLOCK_COUNT;
    constexpr int SizeWithoutLight = CHUNK_BLOCK_COUNT + CHUNK_BLOCK_COUNT / 2 + CHUNK_COLUMNS;
    std::vector<unsigned char> bytes = regionFile->readChunk(x, z, SizeWithoutLight);
    if (bytes.empty()) {
        if (loadedLevelData) LOGW("Chunk {}, {} is damaged or missing, it is generated again\n", x, z);
        return nullptr;
    }
    RakNet::BitStream chunkData(bytes.data(), static_cast<unsigned int>(bytes.size()), false);

    unsigned char* blockIds = new unsigned char[CHUNK_BLOCK_COUNT];
    chunkData.Read((char*)blockIds, CHUNK_BLOCK_COUNT);

    LevelChunk* levelChunk = new LevelChunk(level, blockIds, x, z);
    chunkData.Read((char*)levelChunk->data.data, CHUNK_BLOCK_COUNT / 2);
    // LightEngine calculates the light anew
    if (bytes.size() >= SizeWithoutLight + LightSize) chunkData.IgnoreBytes(LightSize);
    chunkData.Read((char*)levelChunk->updateMap, CHUNK_COLUMNS);

    //bool dbg = (x == 7 && z == 9);

    //int t = 0;
    //for (int i = 0; i < CHUNK_COLUMNS; ++i) {
    //  char bits = levelChunk->updateMap[i];
    //  t += (bits != 0);
    //  int xx = x * 16 + i%16;
    //  int zz = z * 16 + i/16;
    //  if (dbg && xx == 125 && zz == 152) {
    //      LOGI("xz: {}, {}: {}\n", xx, zz, bits);
    //      for (int j = 0; j < 8; ++j) {
    //          if (bits & (1 << j)) {
    //              LOGI("{} - {}\n", j << 4, ((j+1) << 4) - 1);
    //          }
    //      }
    //  }
    //}

    //
    // Convert LevelChunks here if necessary
    //
    //LOGI("level version: {}: upd: {} - ({}, {})\n", loadedStorageVersion, t, x, z);
    bool changed = false;

    // Loaded level has old Cloth types (one Tile* per color)
    if (loadedStorageVersion == 1) changed |= LevelConverters::v1_ClothIdToClothData(levelChunk);

    // Loaded level is newer than our level - replace all unavailable block types
    //if (loadedStorageVersion > SharedConstants::StorageVersion)
    changed |= LevelConverters::ReplaceUnavailableBlocks(levelChunk);

    levelChunk->recalcHeightmap();
    levelChunk->unsaved = changed;
    levelChunk->terrainPopulated = true;
    levelChunk->createdFromSave = true;

    return levelChunk;
}

void ExternalFileLevelStorage::saveEntities(Level* level, LevelChunk* levelChunk) {
    lastSavedEntitiesTick = tickCount;
    if (isReadOnly) return;

    ListTag entityTags;
    for (Entity* e : level->entities) {
        CompoundTag tag;
        if (e->save(tag)) entityTags.add(std::move(tag));
    }

    ListTag tileEntityTags;
    for (TileEntity* e : level->tileEntities) {
        CompoundTag tag;
        if (e->shouldSave() && e->save(tag)) tileEntityTags.add(std::move(tag));
    }

    CompoundTag base;
    base.put("Entities", std::move(entityTags));
    base.put("TileEntities", std::move(tileEntityTags));
    const std::vector<unsigned char> data = NbtIo::write(base);

    FILE* fp = fopen((levelPath + "/entities.dat").c_str(), "wb");
    if (fp) {
        const int version = 1;
        const int numBytes = static_cast<int>(data.size());
        fwrite("ENT\0", 1, 4, fp);
        fwrite(&version, sizeof(int), 1, fp);
        fwrite(&numBytes, sizeof(int), 1, fp);
        fwrite(data.data(), 1, numBytes, fp);
        fclose(fp);
    }
}

// A mount is saved inside the tag of its rider
static void addLoadedEntity(Level* level, const CompoundTag& tag) {
    Entity* rider = EntityFactory::loadEntity(tag, level);
    if (!rider) return;
    level->addEntity(rider);

    const CompoundTag* riderTag = &tag;
    while (riderTag->contains("Riding", TagType::Compound)) {
        const CompoundTag& mountTag = riderTag->getCompound("Riding");
        Entity* mount = EntityFactory::loadEntity(mountTag, level);
        if (!mount) return;
        level->addEntity(mount);
        rider->startRiding(*mount);
        rider = mount;
        riderTag = &mountTag;
    }
}

static void addLoadedTileEntity(Level* level, const CompoundTag& tag) {
    std::unique_ptr<TileEntity> e(TileEntity::loadStatic(tag));
    if (!e) return;

    LevelChunk* chunk = level->getChunkAt(e->x, e->z);
    if (!Tile::isEntityTile[level->getTile(e->x, e->y, e->z)]) {
        LOGW("{} at {}, {}, {} is lost with its tile\n", tag.getString("id"), e->x, e->y, e->z);
    } else if (chunk->hasTileEntityAt(e.get())) {
        LOGE("Already have TileEntity at {}, {} to add {}\n", e->x, e->z, e->type);
    } else {
        LOGV("Adding TileEntity {} to {}, {}, {}\n", e->type, e->x, e->y, e->z);
        chunk->addTileEntity(e.release());
    }
}

void ExternalFileLevelStorage::loadEntities(Level* level, LevelChunk* chunk) {
    lastSavedEntitiesTick = tickCount;
    FILE* fp = fopen((levelPath + "/entities.dat").c_str(), "rb");
    if (!fp) return;

    char header[5] = {};
    int version = 0, numBytes = 0;
    const bool headerRead = fread(header, 1, 4, fp) == 4 && fread(&version, sizeof(int), 1, fp) == 1 &&
                            fread(&numBytes, sizeof(int), 1, fp) == 1;
    const int left = getRemainingFileSize(fp);
    LOGV("header: {}, version: {}, bytes: {} (remaining: {})\n", header, version, numBytes, left);

    std::vector<unsigned char> data(headerRead && numBytes > 0 && numBytes <= left ? numBytes : 0);
    const bool complete = !data.empty() && fread(data.data(), data.size(), 1, fp) == 1;
    fclose(fp);
    if (!complete) return;

    const std::optional<CompoundTag> tag = NbtIo::read(data);
    if (!tag) return;

    const ListTag& entityTags = tag->getList("Entities");
    for (int i = 0; i < entityTags.size(); ++i)
        if (const CompoundTag* entityTag = entityTags.getCompound(i)) addLoadedEntity(level, *entityTag);

    const ListTag& tileEntityTags = tag->getList("TileEntities");
    for (int i = 0; i < tileEntityTags.size(); ++i)
        if (const CompoundTag* tileEntityTag = tileEntityTags.getCompound(i))
            addLoadedTileEntity(level, *tileEntityTag);
}

void ExternalFileLevelStorage::saveGame(Level* level) {
    saveEntities(level, nullptr);
}

int ExternalFileLevelStorage::savePendingUnsavedChunks(int maxCount) {
    if (maxCount < 0) maxCount = static_cast<int>(unsavedChunkList.size());

    int count = 0;
    while (++count <= maxCount && !unsavedChunkList.empty()) {

        UnsavedChunkList::iterator it = unsavedChunkList.begin();
        UnsavedChunkList::iterator remove = unsavedChunkList.begin();
        UnsavedLevelChunk* oldest = &(*it);

        for (; it != unsavedChunkList.end(); ++it) {
            if ((*it).addedToList < oldest->addedToList) {
                oldest = &(*it);
                remove = it;
            }
        }
        LevelChunk* chunk = oldest->chunk;
        unsavedChunkList.erase(remove);

        save(level, chunk);
    }
    return count;
}

void ExternalFileLevelStorage::saveAll(Level* level, std::vector<LevelChunk*>& levelChunks) {
    ChunkStorage::saveAll(level, levelChunks);
    int numChunks = savePendingUnsavedChunks(-1);
    LOGV("Saving {} additional chunks.\n", numChunks);
}
