#ifndef NET_MINECRAFT_WORLD_LEVEL__Level_H__
#define NET_MINECRAFT_WORLD_LEVEL__Level_H__

//package net.minecraft.world.level;

#include <map>
#include <memory>
#include <set>
#include <string>

#include "LevelSettings.h"
#include "LevelConstants.h"
#include "ChunkPos.h"
#include "TickNextTickData.h"
#include "storage/LevelData.h"
#include "LightEngine.h"
#include "LightLayer.h"
#include "LevelSource.h"
#include "../Difficulty.h"
#include "../Pos.h"
#include "../../SharedConstants.h"

#include "biome/Biome.h"

class BiomeSource;
class DamageSource;
class Dimension;
class ChunkSource;
class LevelStorage;
class Path;
class TripodCamera;
class Player;
class PathFinder;
class TilePos;
struct PathOptions;
class LevelListener;
class IRakNetInstance;
class TileEntity;

using EntityList = std::vector<Entity*>;
using EntityMap = std::map<int, Entity*>;
using TileEntityList = std::vector<TileEntity*>;
using PlayerList = std::vector<Player*>;
using ListenerList = std::vector<LevelListener*>;
using ChunkPosSet = std::set<ChunkPos>;
using TickDataSet = std::set<TickNextTickData>;

struct PRInfo {
    PRInfo(Entity* e, int ticks) : e(e), ticks(ticks) {}
    Entity* e;
    int ticks;
};
using PendingList = std::vector<PRInfo>;

struct AdventureSettings {
    AdventureSettings();

    bool doTickTime;
    bool noPvP;
    bool noPvM;
    bool noMvP;
    bool immutableWorld;
    bool showNameTags;
};

class Level : public LevelSource
{
    static constexpr int MAX_TICK_TILES_PER_TICK = 100; // was 1000

public:
    static constexpr int MAX_LEVEL_SIZE = 32000000;
    static constexpr short DEPTH = LEVEL_HEIGHT;
    static constexpr short SEA_LEVEL = DEPTH / 2 - 1;

    static constexpr int MAX_BRIGHTNESS = 15;
    static constexpr int TICKS_PER_DAY =
        SharedConstants::TicksPerSecond * 60 * 16; // SharedConstants::TicksPerSecond * 60 * 12; // ORG:20*60*20
    static constexpr int MIDDLE_OF_NIGHT_TIME = 12000;
    static constexpr int genDepthBits = 7;
    static constexpr int genDepthBitsPlusFour = genDepthBits + 4;
    static constexpr int genDepth = 1 << genDepthBits;
    static constexpr int genDepthMinusOne = genDepth - 1;

    Level(
        LevelStorage* levelStorage, const std::string& levelName, const LevelSettings& settings, int generatorVersion,
        Dimension* fixedDimension = nullptr
    );
    ~Level() override;

    void
    _init(const std::string& levelName, const LevelSettings& settings, int levelVersion, Dimension* fixedDimension);

    void validateSpawn();

    int getTopTile(int x, int z);
    int getTopTileY(int x, int z);
    int getTopSolidBlock(int x, int z);
    // Moves pos down past the tiles it is in and the air below them, onto a solid tile
    bool findNextTopSolidTileUnder(TilePos& pos);

    bool isEmptyTile(int x, int y, int z) override;
    bool isSolidRenderTile(int x, int y, int z) override;
    bool isSolidBlockingTile(int x, int y, int z) override;
    // Something can rest on top: a solid tile, upside-down stairs or a top slab
    bool isTopSolidBlocking(int x, int y, int z);

    int getTile(int x, int y, int z) override;
    bool setTile(int x, int y, int z, int tile);

    bool hasChunkAt(int x, int y, int z);
    bool hasChunksAt(int x, int y, int z, int r);
    bool hasChunksAt(int x0, int y0, int z0, int x1, int y1, int z1);
    bool hasChunk(int x, int z);
    LevelChunk* getChunkAt(int x, int z);
    LevelChunk* getChunk(int x, int z);

    bool setTileAndDataNoUpdate(int x, int y, int z, int tile, int data);
    bool setTileNoUpdate(int x, int y, int z, int tile);

    int getData(int x, int y, int z) override;
    void setData(int x, int y, int z, int data);
    bool setDataNoUpdate(int x, int y, int z, int data);
    bool setTileAndData(int x, int y, int z, int tile, int data);
    void sendTileUpdated(int x, int y, int z);

    void lightColumnChanged(int x, int z, int y0, int y1);

    void setTileDirty(int x, int y, int z);
    void setTilesDirty(int x0, int y0, int z0, int x1, int y1, int z1);

    const Material* getMaterial(int x, int y, int z) override;

    void loadPlayer(Player* player, bool doAddPlayer);

    void swap(int x1, int y1, int z1, int x2, int y2, int z2);

    void updateNeighborsAt(int x, int y, int z, int tile);

    int getHeightmap(int x, int z);
    BiomeSource* getBiomeSource();
    Biome* getBiome(int x, int z) override;

    int getRawBrightness(int x, int y, int z);
    int getRawBrightness(int x, int y, int z, bool propagate);
    // For the mobs. Drawing takes getLight
    float getBrightness(int x, int y, int z);
    CellLight getLight(int x, int y, int z) override;
    int getBrightness(const LightLayer& layer, int x, int y, int z);

    // Until then the light is that of before the last changes of tiles
    void updateLights();
    void sendLightChanged(int x, int y, int z);
    bool hasListeners() const { return !_listeners.empty(); }

    //HitResult clip(const Vec3& a, const Vec3& b);
    /// The first tile on the way, but not the one whose cell the way starts in
    HitResult clip(const Vec3& a, const Vec3& b, bool liquid = false, bool solidOnly = false);
    /// What a player aims at: also the tile in the cell of the eye, such as a door it stands close to
    HitResult pickTile(const Vec3& eye, const Vec3& to);

    bool addEntity(Entity* e);
    void removeEntity(Entity* e);
    void removePlayer(Player* player);
    //void removeEntityImmediately(Entity* e);
    //void removeAllPendingEntityRemovals();
    Entity* getEntity(int entityId);
    Mob* getMob(int entityId);

    Biome::MobSpawnerData getRandomMobSpawnAt(const MobCategory& mobCategory, int x, int y, int z);

    void addListener(LevelListener* listener);
    void removeListener(LevelListener* listener);

    void dispatchEntityData(Entity* e);

    std::vector<AABB> boxes;
    std::vector<AABB>& getCubes(const Entity* source, const AABB& box);

    bool isDay();
    float getTimeOfDay(float a);
    // From 0, the full moon, to 7; turns each day
    int getMoonPhase();
    // 1 at full moon down to 0 at new moon
    float getMoonBrightness();
    // From 0 on easy to 1 on hard: how often monsters spawn with armour, the "special multiplier" of 0.12
    float getSpecialMultiplier();

    float getSunAngle(float a);
    int getSkyDarken(float a);

    bool canSeeSky(int x, int y, int z);
    int getLightDepth(int x, int z);
    float getStarBrightness(float a);
    bool isSkyLit(int x, int y, int z);

    void tickEntities();
    virtual void tick();
    void tick(Entity* e);
    void tick(Entity* e, bool actual);
    bool tickPendingTicks(bool force);
    // Ticks scheduled from now on go to this queue instead of the level's own, NULL gives them back to it.
    // Returns the queue used before
    TickDataSet* setTickQueue(TickDataSet* queue);
    // Runs the ticks of the queue, and those they schedule there, whatever their delays
    void tickAllPendingTicks(TickDataSet& queue);
    void animateTick(int xt, int yt, int zt);
    void addToTickNextTick(int x, int y, int z, int tileId, int tickDelay);

    bool isUnobstructed(const AABB& aabb);
    float getSeenPercent(const Vec3& center, const AABB& bb);

    void explode(Entity* source, float x, float y, float z, float r);
    void explode(Entity* source, float x, float y, float z, float r, bool fire);

    bool containsAnyLiquid(const AABB& box);
    bool containsFireTile(const AABB& box);
    bool containsMaterial(const AABB& box, const Material* material);
    bool containsLiquid(const AABB& box, const Material* material);

    bool checkAndHandleWater(const AABB& box, const Material* material, Entity* e);
    // Puts out the fire on the given face of the tile; true if there was one
    bool extinguishFire(int x, int y, int z, int face);

    //void addEntities(const EntityList& list);
    //void removeEntities(const EntityList& list);
    //void ensureAdded(Entity* entity);
    EntityList& getEntities(Entity* except, const AABB& bb);
    const EntityList& getAllEntities();

    TileEntity* getTileEntity(int x, int y, int z);
    void setTileEntity(int x, int y, int z, TileEntity* tileEntity);
    void removeTileEntity(int x, int y, int z);
    void tileEntityChanged(int x, int y, int z, TileEntity* te);

    void prepare();
    bool isNew() { return _isNew; }
    // Once every chunk is there: a new world has no changes yet, in a saved one the generated chunks replace lost ones
    void markGeneratedChunks();

    int getSeaLevel();

    bool mayPlace(int tileId, int x, int y, int z, bool ignoreEntities, unsigned char face);
    bool mayInteract(Player* player, int xt, int yt, int zt);

    bool findPath(Path* path, Entity* from, Entity* to, float maxDist, const PathOptions& options);
    bool findPath(Path* path, Entity* from, int x, int y, int z, float maxDist, const PathOptions& options);

    bool getDirectSignal(int x, int y, int z, int dir);
    bool hasDirectSignal(int x, int y, int z);
    bool getSignal(int x, int y, int z, int dir);
    bool hasNeighborSignal(int x, int y, int z);

    Player* getNearestPlayer(Entity* source, float maxDist);
    Player* getNearestPlayer(float x, float y, float z, float maxDist);
    // The nearest player a monster goes for: not invulnerable, noticed closer when sneaking
    Player* getNearestAttackablePlayer(Entity* source, float maxDist);
    int getEntitiesOfType(int entityType, const AABB& bb, EntityList& list);
    int getEntitiesOfClass(int type, const AABB& bb, EntityList& list);
    int countInstanceOfBaseType(int baseTypeId);

    // Not currently used in MC either but will perhaps be used later.
    virtual void updateSleepingPlayerList() {}
    long getTime();
    void setTime(long time);
    /// Is it allowed here? A guest knows it from the host
    bool getRule(WorldRule rule) const { return levelData.getRule(rule); }
    /// A broken block leaves nothing where everyone is creative
    bool leavesItems() const;
    /// Applies the rules that are kept in AdventureSettings
    void updateAdventureSettings();
    /// Stops the sky where it is, or lets it go on from there. Tells the guests
    void setDayCycle(bool isMoving);
    void setDifficulty(int difficulty);
    long getSeed();
    Pos getSharedSpawnPos();
    void setSpawnPos(Pos spawnPos);
    void setSpawnSettings(bool spawnEnemies, bool spawnFriendlies);

    ChunkSource* getChunkSource();
    LevelStorage* getLevelStorage();
    LevelData* getLevelData();

    void saveLevelData();
    //void savePlayerData();
    void saveGame();
    void loadEntities();

    void addParticle(const std::string& id, float x, float y, float z, float xd, float yd, float zd, int data = 0);
    void addParticle(ParticleType::Id id, float x, float y, float z, float xd, float yd, float zd, int data = 0);
    void playSound(Entity* entity, const std::string& name, float volume, float pitch);
    void playSound(float x, float y, float z, const std::string& name, float volume, float pitch);
    void levelEvent(Player* source, int type, int x, int y, int z, int data);
    void tileEvent(int x, int y, int z, int b0, int b1);
    void playerDied(Player& player, const DamageSource& source);
    void broadcastEntityEvent(Entity* e, char eventId);
    // Shows the guests a blow of the mob
    void broadcastSwing(Mob& mob);
    // Tells the guests whom the rider rides now
    void broadcastRiding(Entity& rider);

    void awakenAllPlayers();

    void takePicture(TripodCamera* cam, Entity* e);
    /**
     * Sets the initial spawn, created this method so we could do a special
     * location for the demo version.
     */
    /*virtual*/ void setInitialSpawn();
    bool inRange(int x, int y, int z);

protected:
    /*virtual*/ void entityAdded(Entity* e);
    /*virtual*/ void entityRemoved(Entity* e);
    /*virtual*/ void tileUpdated(int x, int y, int z, int tile);
    void updateSkyDarken();

    virtual ChunkSource* createChunkSource();

private:
    HitResult clipTile(int x, int y, int z, const Vec3& from, const Vec3& to, bool liquid, bool solidOnly);

    // The last three are of the changed block
    void neighborChanged(int x, int y, int z, int type, int xSource, int ySource, int zSource);
    //void saveAllChunks();
    void tickTiles();

public:
    LightEngine lightEngine;
    bool instaTick = false;
    bool isClientSide = false;
    // A guest waits for the changes of the host, but the chunks that it creates have to be the same
    bool runsTiles() const { return !isClientSide || isGeneratingTerrain; }
    bool isGeneratingTerrain;
    int difficulty = Difficulty::NORMAL;
    AdventureSettings adventureSettings;

    int isNightMode();
    void setNightMode(bool isNightMode);

    EntityList entities;
    EntityMap entityIdLookup;
    TileEntityList tileEntities;
    TileEntityList pendingTileEntities;
    bool updatingTileEntities = false;
    PlayerList players;

    int skyDarken = 0;
    bool noNeighborUpdate = false;

    Dimension* dimension;
    IRakNetInstance* raknetInstance = nullptr;
    Random random;

protected:
    bool isFindingSpawn = false;

    ListenerList _listeners;
    ChunkSource* _chunkSource = nullptr;
    LevelStorage* const levelStorage;
    LevelData levelData;

    bool _spawnFriendlies = true;
    bool _spawnEnemies = true;

    unsigned int _randValue = 42184323;
    unsigned int _addend = 1013904223;

private:
    // By how many ticks the next tick moves the time
    long getTimeStep() const;

    EntityList _es;
    //EntityList  _entitiesToRemove;
    TickDataSet _tickNextTickSet;
    TickDataSet* _tickQueue = nullptr;
    ChunkPosSet _chunksToPoll;
    EntityMap _pendingEntityData;
    bool _isNew = false;
    bool _nightMode = false;
    PathFinder* _pathFinder = nullptr;

    double _lastSavedPlayerTime = 0; // @attn: @time: clock starts on 0 now, change if not
    PendingList _pendingPlayerRemovals;
};

#endif /*NET_MINECRAFT_WORLD_LEVEL__Level_H__*/
