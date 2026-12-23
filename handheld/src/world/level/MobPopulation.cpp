#include "MobPopulation.h"

#include "Level.h"
#include "../entity/Mob.h"
#include "../entity/MobCategory.h"
#include "../../util/Mth.h"
#include "../../util/Random.h"

// The chunk list of 0.11.1, x from -3 to 4 and z from -3 to 4. It leaves out
// the player's chunk (P) and the one east of it.
constexpr int MapLeft = -3, MapTop = -3, MapSize = 8;
// clang-format off
static const char* const CountedChunkMap[MapSize] = {
    ".#####..",
    "#######.",
    "########",
    "###P.###",
    "########",
    "#######.",
    ".######.",
    "...#....",
};
// clang-format on

// The caps are for 50 chunks
constexpr float CapPerChunk = 0.02f;

static int chunkOf(float coord) {
    return Mth::floor(coord) >> 4;
}

MobPopulation::MobPopulation(Level* level, const Entity& player, bool spawnEnemies, bool spawnFriendlies)
    : _spawnEnemies(spawnEnemies), _spawnFriendlies(spawnFriendlies) {
    const int xc = chunkOf(player.x), zc = chunkOf(player.z);
    for (Entity* e : level->getAllEntities()) {
        if (!e->isMob() || !isCountedChunk(chunkOf(e->x) - xc, chunkOf(e->z) - zc)) continue;
        Mob* mob = (Mob*)e;
        for (const MobCategory* category : MobCategory::values)
            if (category->contains(*mob)) ++_counts[mob->isSurfaceMob()][category];
    }
}

bool MobPopulation::allows(const MobCategory& category, bool surface, Random& random) const {
    if (!(category.isFriendly() ? _spawnFriendlies : _spawnEnemies)) return false;
    const int cap = (int)(getCountedChunks() * CapPerChunk * category.getSpawnCap(surface));
    if (cap <= 0) return false;
    const int count = getCount(category, surface);
    return count < cap && count < random.nextInt(cap);
}

bool MobPopulation::isCountedChunk(int dx, int dz) {
    const int col = dx - MapLeft, row = dz - MapTop;
    if (col < 0 || col >= MapSize || row < 0 || row >= MapSize) return false;
    return CountedChunkMap[row][col] == '#';
}

int MobPopulation::getCountedChunks() {
    static int counted = 0;
    if (counted == 0)
        for (int row = 0; row < MapSize; ++row)
            for (int col = 0; col < MapSize; ++col)
                counted += CountedChunkMap[row][col] == '#';
    return counted;
}

int MobPopulation::getCount(const MobCategory& category, bool surface) const {
    std::map<const MobCategory*, int>::const_iterator it = _counts[surface].find(&category);
    return it == _counts[surface].end() ? 0 : it->second;
}
