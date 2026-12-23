#include "RandomPos.h"

#include "../../PathfinderMob.h"
#include "../../../level/Level.h"
#include "../../../level/TilePos.h"
#include "../../../../util/Mth.h"

constexpr int Tries = 10;

bool RandomPos::getPos(Vec3& outPos, PathfinderMob* mob, int xzDist, int yDist) {
    return generateRandomPos(outPos, mob, xzDist, yDist, nullptr);
}

bool RandomPos::getPosTowards(Vec3& outPos, PathfinderMob* mob, int xzDist, int yDist, const Vec3& towardsPos) {
    const Vec3 dir = towardsPos - Vec3(mob->x, mob->y, mob->z);
    return generateRandomPos(outPos, mob, xzDist, yDist, &dir);
}

bool RandomPos::getPosAvoid(Vec3& outPos, PathfinderMob* mob, int xzDist, int yDist, const Vec3& avoidPos) {
    const Vec3 dir = Vec3(mob->x, mob->y, mob->z) - avoidPos;
    return generateRandomPos(outPos, mob, xzDist, yDist, &dir);
}

static int randomOffset(Random& random, int dist) {
    return dist > 0 ? random.nextInt(2 * dist) - dist : 0;
}

// Tries keep to the given direction; a mob with a home area leans towards its center
bool RandomPos::generateRandomPos(Vec3& outPos, PathfinderMob* mob, int xzDist, int yDist, const Vec3* dir) {
    Random& random = mob->random;
    const TilePos mobPos(Mth::floor(mob->x), Mth::floor(mob->y), Mth::floor(mob->z));

    bool restrict = false;
    if (mob->hasRestriction()) {
        const TilePos& center = mob->getRestrictCenter();
        const float dx = (float)(center.x - mobPos.x);
        const float dy = (float)(center.y - mobPos.y);
        const float dz = (float)(center.z - mobPos.z);
        const float reach = mob->getRestrictRadius() + xzDist;
        restrict = dx * dx + dy * dy + dz * dz + 4 < reach * reach;
    }

    bool hasBest = false;
    TilePos best(0, 0, 0);
    float bestValue = -99999;
    for (int i = 0; i < Tries; i++) {
        int xt = randomOffset(random, xzDist);
        const int yt = randomOffset(random, yDist);
        int zt = randomOffset(random, xzDist);
        if (dir != nullptr && xt * dir->x + zt * dir->z < 0) continue;

        if (mob->hasRestriction() && xzDist > 1) {
            const TilePos& center = mob->getRestrictCenter();
            const int lean = random.nextInt(xzDist / 2);
            xt += center.x >= mob->x ? lean : -lean;
            const int leanZ = random.nextInt(xzDist / 2);
            zt += mob->z <= center.z ? leanZ : -leanZ;
        }

        TilePos pos(mobPos.x + xt, mobPos.y + yt, mobPos.z + zt);
        if (!snapToGround(pos, mob, yDist)) continue;
        if (restrict && !mob->isWithinRestriction(pos)) continue;

        const float value = mob->getWalkTargetValue(pos.x, pos.y, pos.z);
        if (value > bestValue) {
            bestValue = value;
            best = pos;
            hasBest = true;
        }
    }

    if (!hasBest) return false;
    outPos.set((float)best.x, (float)best.y, (float)best.z);
    return true;
}

// Moves the spot to the nearest floor below it, or else above it, within yDist of the mob
bool RandomPos::snapToGround(TilePos& pos, PathfinderMob* mob, int yDist) {
    Level* level = mob->level;
    if (level->isSolidBlockingTile(pos.x, pos.y, pos.z) && !level->isSolidBlockingTile(pos.x, pos.y + 1, pos.z))
        return true;

    const int lowY = (int)mob->y - yDist;
    for (int y = pos.y; y >= lowY; --y) {
        if (level->isSolidBlockingTile(pos.x, y, pos.z) && !level->isSolidBlockingTile(pos.x, y + 1, pos.z)) {
            pos.y = y + 1;
            return true;
        }
    }

    // Going up, the spot ends a tile higher than the floor it found, as in 0.12
    const int highY = (int)mob->y + yDist;
    bool belowSolid = level->isSolidBlockingTile(pos.x, pos.y, pos.z);
    for (int y = pos.y + 1; y <= highY; ++y) {
        const bool solid = level->isSolidBlockingTile(pos.x, y, pos.z);
        if (belowSolid && !solid) {
            pos.y = y + 1;
            return true;
        }
        belowSolid = solid;
    }
    return false;
}
