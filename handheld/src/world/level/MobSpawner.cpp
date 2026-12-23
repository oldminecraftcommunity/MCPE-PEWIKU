#include "MobSpawner.h"

#include <vector>

#include "Level.h"
#include "MobPopulation.h"
#include "TilePos.h"
#include "biome/Biome.h"
#include "material/Material.h"
#include "tile/LeafTile.h"
#include "../entity/EntityTypes.h"
#include "../entity/MobCategory.h"
#include "../entity/MobFactory.h"
#include "../entity/animal/Animal.h"
#include "../entity/monster/Monster.h"
#include "../entity/player/Player.h"
#include "../../util/Mth.h"
#include "../../util/WeighedRandom.h"

// Mobs spawn 24 to 54 blocks from the player and may despawn further out, up to
// where Mob::checkDespawn removes them anyway
constexpr float SpawnRingMin = 24, SpawnRingMax = 54, DespawnRingMax = 96;
// Each try picks a tile 2 back to 1 ahead of the floor tile on x and z
constexpr int ClusterTries = 5, ClusterSpread = 4;
constexpr int MaxLeafSpiderBrightness = 7;
constexpr float NaturalBabyChance = 0.5f;

// A mob type and the category it spawns in
struct SpawnChoice {
    SpawnChoice() : category(nullptr), mobType(0) {}
    SpawnChoice(const MobCategory& category, int mobType) : category(&category), mobType(mobType) {}

    const MobCategory* category;
    int mobType;
};

static const MobCategory& getCategoryOn(Level* level, int tile, int x, int y, int z) {
    if (level->getMaterial(x, y, z)->isLiquid()) return MobCategory::waterCreature;
    const bool daylight =
        level->getRawBrightness(x, y + 1, z) > Monster::MaxSpawnBrightness && level->canSeeSky(x, y + 1, z);
    return tile == Tile::grass->id && daylight ? MobCategory::creature : MobCategory::monster;
}

// What spawns on top of a tile (Tile::getMobToSpawn in 0.11): only spiders on
// dark leaves, animals on grass by day under the sky, monsters on the rest
static SpawnChoice chooseMobOn(Level* level, int x, int y, int z) {
    const int tile = level->getTile(x, y, z);
    if (tile == 0) return SpawnChoice();
    if (tile == Tile::leaves->id) {
        if (level->getRawBrightness(x, y, z) > MaxLeafSpiderBrightness) return SpawnChoice();
        return SpawnChoice(MobCategory::monster, MobTypes::Spider);
    }
    const MobCategory& category = getCategoryOn(level, tile, x, y, z);
    Biome::MobSpawnerData data = level->getRandomMobSpawnAt(category, x, y, z);
    return data.isValid() ? SpawnChoice(category, data.mobClassId) : SpawnChoice();
}

// The rings are around one player, and must not reach into sight of the others
static bool isNearOtherPlayer(Level* level, const Player& player, float x, float y, float z, float range) {
    for (Player* other : level->players)
        if (other != &player && !other->removed && other->distanceToSqr(x, y, z) < range * range) return true;
    return false;
}

/*static*/
void MobSpawner::tick(Level* level, bool spawnEnemies, bool spawnFriendlies) {
    if (level->players.empty()) return;
    const Player& player = *level->players[level->random.nextInt((int)level->players.size())];
    const MobPopulation population(level, player, spawnEnemies, spawnFriendlies);

    TilePos floor = getRingPos(level, player, SpawnRingMin, SpawnRingMax);
    if (!level->hasChunk(floor.x >> 4, floor.z >> 4)) return;
    // The surface first, then the floor of every cave under it
    bool surface = true;
    do {
        spawnCluster(level, player, population, floor, surface);
        surface = false;
    } while (level->findNextTopSolidTileUnder(floor));

    despawnOne(level, player);
}

// Each try may spawn one mob, chosen on its own
/*static*/
void MobSpawner::spawnCluster(
    Level* level, const Player& player, const MobPopulation& population, const TilePos& floor, bool surface
) {
    Random& random = level->random;
    for (int i = 0; i < ClusterTries; ++i) {
        const int z = floor.z + random.nextInt(ClusterSpread) - ClusterSpread / 2;
        const int x = floor.x + random.nextInt(ClusterSpread) - ClusterSpread / 2;
        const SpawnChoice choice = chooseMobOn(level, x, floor.y, z);
        if (!choice.category || !population.allows(*choice.category, surface, random)) continue;
        const int y = floor.y + 1;
        if (!isSpawnPositionOk(*choice.category, level, x, y, z)) continue;
        if (isNearOtherPlayer(level, player, (float)x, (float)y, (float)z, SpawnRingMin)) continue;

        Mob* mob = MobFactory::CreateMob(choice.mobType, level);
        if (!mob) continue;
        // On the corner of the tile, as in 0.11
        mob->moveTo((float)x, (float)y, (float)z, random.nextFloat() * 360, 0);
        if (!mob->canSpawn()) {
            delete mob;
            continue;
        }
        if (surface && MobCategory::monster.contains(*mob)) ((Monster*)mob)->setNightly();
        addNewMob(level, mob);
    }
}

// A random entity in a chunk beyond the spawn ring leaves if it should
/*static*/
void MobSpawner::despawnOne(Level* level, const Player& player) {
    const TilePos pos = getRingPos(level, player, SpawnRingMax, DespawnRingMax);
    const int xc = pos.x >> 4, zc = pos.z >> 4;
    if (!level->hasChunk(xc, zc)) return;

    std::vector<Entity*> inChunk;
    for (Entity* e : level->getAllEntities())
        if (Mth::floor(e->x) >> 4 == xc && Mth::floor(e->z) >> 4 == zc) inChunk.push_back(e);
    if (inChunk.empty()) return;

    Entity* e = inChunk[level->random.nextInt((int)inChunk.size())];
    if (!e->isMob() || !((Mob*)e)->shouldDespawn()) return;
    if (!isNearOtherPlayer(level, player, e->x, e->y, e->z, SpawnRingMax)) e->remove();
}

// A point at a random angle, its distance more often in the middle of the
// range, moved down onto the top solid tile
/*static*/
TilePos MobSpawner::getRingPos(Level* level, const Player& player, float minDist, float maxDist) {
    Random& random = level->random;
    const float dist = minDist + (maxDist - minDist) * (random.nextFloat() + random.nextFloat()) * 0.5f;
    const float angle = random.nextFloat() * Mth::TWO_PI;
    TilePos pos(
        Mth::floor(player.x + Mth::cos(angle) * dist), Level::DEPTH, Mth::floor(player.z - Mth::sin(angle) * dist)
    );
    level->findNextTopSolidTileUnder(pos);
    return pos;
}

/*static*/
void MobSpawner::postProcessSpawnMobs(
    Level* level, Biome* biome, int xo, int zo, int cellWidth, int cellHeight, Random* random
) {
    Biome::MobList& mobs = biome->getMobs(MobCategory::creature);
    if (mobs.empty()) return;

    while (random->nextFloat() < biome->getCreatureProbability()) {
        const Biome::MobSpawnerData* type = (const Biome::MobSpawnerData*)WeighedRandom::getRandomItem(random, mobs);
        const int count = type->minCount + random->nextInt(1 + type->maxCount - type->minCount);
        const int startX = xo + random->nextInt(cellWidth);
        const int startZ = zo + random->nextInt(cellHeight);
        int x = startX, z = startZ;

        for (int c = 0; c < count; c++) {
            bool success = false;
            for (int attempts = 0; !success && attempts < 4; attempts++) {
                // These mobs always spawn on the top solid tile
                const int y = level->getTopSolidBlock(x, z);
                if (isSpawnPositionOk(MobCategory::creature, level, x, y, z)) {
                    if (Mob* mob = MobFactory::CreateMob(type->mobClassId, level)) {
                        mob->moveTo(x + 0.5f, (float)y, z + 0.5f, random->nextFloat() * 360, 0);
                        addNewMob(level, mob);
                        success = true;
                    }
                }

                x += random->nextInt(5) - random->nextInt(5);
                z += random->nextInt(5) - random->nextInt(5);
                while (x < xo || x >= xo + cellWidth || z < zo || z >= zo + cellHeight) {
                    x = startX + random->nextInt(5) - random->nextInt(5);
                    z = startZ + random->nextInt(5) - random->nextInt(5);
                }
            }
        }
    }
}

// The tile a mob spawns in: free of solid tiles with room for the head, and in
// water for water mobs, out of liquid for the rest
/*static*/
bool MobSpawner::isSpawnPositionOk(const MobCategory& category, Level* level, int x, int y, int z) {
    if (level->isSolidBlockingTile(x, y + 1, z)) return false;
    const bool inLiquid = level->getMaterial(x, y, z)->isLiquid();
    if (category.getSpawnPositionMaterial() == Material::water) return inLiquid;
    return !inLiquid && !level->isSolidBlockingTile(x, y, z);
}

/*static*/
bool MobSpawner::addMob(Level* level, Mob* mob, float x, float y, float z, float yRot, float xRot, bool force) {
    mob->moveTo(x, y, z, yRot, xRot);
    if (!force && !mob->canSpawn()) return false;
    addNewMob(level, mob);
    return true;
}

/*static*/
void MobSpawner::addNewMob(Level* level, Mob* mob) {
    MobFactory::AddNewMob(level, mob);
    makeBabyMob(mob, NaturalBabyChance);
}

/*static*/
void MobSpawner::makeBabyMob(Mob* mob, float probability) {
    static Random babyRandom(98495119L);
    if (MobTypes::BaseCreature == mob->getCreatureBaseType()) {
        if (babyRandom.nextFloat() < probability) ((Animal*)mob)->setAge(-20 * 60 * SharedConstants::TicksPerSecond);
    }
}
