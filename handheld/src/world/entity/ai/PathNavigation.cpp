#include "PathNavigation.h"

#include <cmath>

#include "control/MoveControl.h"
#include "../Mob.h"
#include "../../level/Level.h"
#include "../../level/material/Material.h"
#include "../../level/tile/Tile.h"
#include "../../../util/Mth.h"

constexpr int StuckCheckInterval = 100;
constexpr float StuckDistance = 1.5f;

PathNavigation::PathNavigation(Mob* mob, Level* level)
    : mob(mob), level(level), speed(0), avoidSun(false), tickCount(0), lastStuckCheck(0), lastStuckCheckPos(0, 0, 0) {}

PathNavigation::~PathNavigation() = default;

void PathNavigation::setSpeed(float speed) {
    this->speed = speed;
}

float PathNavigation::getMaxDistance() const {
    return mob->getFollowRange();
}

void PathNavigation::setAvoidWater(bool avoidWater) {
    options.avoidWater = avoidWater;
}
bool PathNavigation::getAvoidWater() const {
    return options.avoidWater;
}
void PathNavigation::setCanOpenDoors(bool canOpenDoors) {
    options.canOpenDoors = canOpenDoors;
}
bool PathNavigation::canOpenDoors() const {
    return options.canOpenDoors;
}
void PathNavigation::setCanPassDoors(bool canPassDoors) {
    options.canPassDoors = canPassDoors;
}
void PathNavigation::setCanFloat(bool canFloat) {
    options.canFloat = canFloat;
}
void PathNavigation::setAvoidSun(bool avoidSun) {
    this->avoidSun = avoidSun;
}

std::unique_ptr<Path> PathNavigation::createPath(float x, float y, float z) {
    if (!canUpdatePath()) return nullptr;
    std::unique_ptr<Path> newPath(new Path());
    if (!level->findPath(newPath.get(), mob, Mth::floor(x), (int)y, Mth::floor(z), getMaxDistance(), options))
        return nullptr;
    return newPath;
}

std::unique_ptr<Path> PathNavigation::createPath(Mob* target) {
    if (!canUpdatePath()) return nullptr;
    std::unique_ptr<Path> newPath(new Path());
    if (!level->findPath(newPath.get(), mob, target, getMaxDistance(), options)) return nullptr;
    return newPath;
}

bool PathNavigation::moveTo(float x, float y, float z, float speed) {
    return moveTo(createPath(x, y, z), speed);
}

bool PathNavigation::moveTo(Mob* target, float speed) {
    return moveTo(createPath(target), speed);
}

// A path like the current one is dropped, so the mob keeps its place on the current one
bool PathNavigation::moveTo(std::unique_ptr<Path> newPath, float speed) {
    if (!newPath) return false;
    if (!newPath->sameAs(path.get())) path = std::move(newPath);
    if (avoidSun) trimPathFromSun();
    if (path->getSize() == 0) return false;

    this->speed = speed;
    lastStuckCheck = tickCount;
    lastStuckCheckPos = getTempMobPos();
    return true;
}

Path* PathNavigation::getPath() {
    return path.get();
}

bool PathNavigation::isDone() const {
    return !path || path->isDone();
}

void PathNavigation::stop() {
    path.reset();
}

void PathNavigation::tick() {
    ++tickCount;
    if (isDone()) return;
    if (canUpdatePath()) updatePath();
    if (isDone()) return;
    followPath();
}

// Aims at the current node, on top of a low tile such as a slab standing there
void PathNavigation::followPath() {
    Vec3 target = path->currentPos(mob);
    const int x = Mth::floor(target.x);
    const int y = Mth::floor(target.y);
    const int z = Mth::floor(target.z);
    const int tileId = level->getTile(x, y, z);
    if (tileId > 0 && tileId != Tile::door_wood->id && tileId != Tile::door_iron->id && tileId != Tile::chest->id) {
        const AABB* box = Tile::tiles[tileId]->getAABB(level, x, y, z);
        if (box != nullptr) target.y = box->y1;
    }
    mob->getMoveControl()->setWantedPosition(target.x, target.y, target.z, speed);
}

bool PathNavigation::canUpdatePath() const {
    return mob->onGround || (options.canFloat && isInLiquid());
}

void PathNavigation::updatePath() {
    const Vec3 mobPos = getTempMobPos();
    Path& path = *this->path;

    // Nodes up to the first change of height
    int firstElevation = path.getSize();
    for (int i = path.getIndex(); i < path.getSize(); ++i) {
        if (path.get(i)->y != (int)mobPos.y) {
            firstElevation = i;
            break;
        }
    }

    const float waypointRadius = Mth::Max(mob->bbWidth, 0.6f);
    for (int i = path.getIndex(); i < firstElevation; ++i) {
        if (mobPos.distanceToSqr(path.getPos(mob, i)) < waypointRadius * waypointRadius) path.setIndex(i + 1);
    }

    // Skips to the farthest node on this height it can walk to straight
    const int sx = (int)std::ceil(mob->bbWidth);
    const int sy = (int)mob->bbHeight + 1;
    for (int i = firstElevation - 1; i >= path.getIndex(); --i) {
        if (canMoveDirectly(mobPos, path.getPos(mob, i), sx, sy, sx)) {
            path.setIndex(i);
            break;
        }
    }

    // Pushed off the path, or stuck on it
    if (tickCount - lastStuckCheck > StuckCheckInterval) {
        if (mobPos.distanceToSqr(lastStuckCheckPos) < StuckDistance * StuckDistance) stop();
        lastStuckCheck = tickCount;
        lastStuckCheckPos = mobPos;
    }
}

// Ends the path before its first node under the open sky, unless the mob is under it already
void PathNavigation::trimPathFromSun() {
    if (level->canSeeSky(Mth::floor(mob->x), (int)(mob->bb.y0 + 0.01f), Mth::floor(mob->z))) return;

    for (int i = 0; i < path->getSize(); ++i) {
        const Node* n = path->get(i);
        if (level->canSeeSky(n->x, n->y, n->z)) {
            path->setSize(i - 1);
            return;
        }
    }
}

Vec3 PathNavigation::getTempMobPos() const {
    return Vec3(mob->x, (float)getSurfaceY(), mob->z);
}

int PathNavigation::getSurfaceY() const {
    if (!mob->isInWater() || !options.canFloat) return (int)(mob->bb.y0 + 0.1f);

    const int x = Mth::floor(mob->x);
    const int z = Mth::floor(mob->z);
    int surface = (int)mob->bb.y0;
    int tileId = level->getTile(x, surface, z);
    int steps = 0;
    while (tileId == Tile::water->id || tileId == Tile::calmWater->id) {
        ++surface;
        tileId = level->getTile(x, surface, z);
        if (++steps > 16) return (int)mob->bb.y0;
    }
    return surface;
}

bool PathNavigation::isInLiquid() const {
    return mob->isInWater() || mob->isInLava();
}

// Walks the tiles on the line between the points, as a grid traversal
bool PathNavigation::canMoveDirectly(const Vec3& startPos, const Vec3& stopPos, int sx, int sy, int sz) {
    int gridPosX = Mth::floor(startPos.x);
    int gridPosZ = Mth::floor(startPos.z);

    float dirX = stopPos.x - startPos.x;
    float dirZ = stopPos.z - startPos.z;
    const float distSqr = dirX * dirX + dirZ * dirZ;
    if (distSqr < 0.000001f) return false;

    const float nf = Mth::invSqrt(distSqr);
    dirX *= nf;
    dirZ *= nf;

    if (!canWalkOn(gridPosX, (int)startPos.y, gridPosZ, sx + 2, sy, sz + 2, startPos, dirX, dirZ)) return false;

    const float deltaX = 1 / Mth::abs(dirX);
    const float deltaZ = 1 / Mth::abs(dirZ);

    float maxX = gridPosX - startPos.x;
    float maxZ = gridPosZ - startPos.z;
    if (dirX >= 0) maxX += 1;
    if (dirZ >= 0) maxZ += 1;
    maxX /= dirX;
    maxZ /= dirZ;

    const int stepX = dirX < 0 ? -1 : 1;
    const int stepZ = dirZ < 0 ? -1 : 1;
    const int gridGoalX = Mth::floor(stopPos.x);
    const int gridGoalZ = Mth::floor(stopPos.z);
    int currentDirX = gridGoalX - gridPosX;
    int currentDirZ = gridGoalZ - gridPosZ;
    while (currentDirX * stepX > 0 || currentDirZ * stepZ > 0) {
        if (maxX < maxZ) {
            maxX += deltaX;
            gridPosX += stepX;
            currentDirX = gridGoalX - gridPosX;
        } else {
            maxZ += deltaZ;
            gridPosZ += stepZ;
            currentDirZ = gridGoalZ - gridPosZ;
        }

        if (!canWalkOn(gridPosX, (int)startPos.y, gridPosZ, sx, sy, sz, startPos, dirX, dirZ)) return false;
    }
    return true;
}

// Free above and solid ground under, ahead of the mob
bool PathNavigation::canWalkOn(
    int x, int y, int z, int sx, int sy, int sz, const Vec3& startPos, float goalDirX, float goalDirZ
) {
    const int startX = x - sx / 2;
    const int startZ = z - sz / 2;
    if (!canWalkAbove(startX, y, startZ, sx, sy, sz, startPos, goalDirX, goalDirZ)) return false;

    for (int xx = startX; xx < startX + sx; xx++) {
        for (int zz = startZ; zz < startZ + sz; zz++) {
            const float dirX = xx + 0.5f - startPos.x;
            const float dirZ = zz + 0.5f - startPos.z;
            if (dirX * goalDirX + dirZ * goalDirZ < 0) continue;
            const int tile = level->getTile(xx, y - 1, zz);
            if (tile <= 0) return false;
            const Material* m = Tile::tiles[tile]->material;
            if (m == Material::water && !mob->isInWater()) return false;
            if (m == Material::lava) return false;
        }
    }
    return true;
}

bool PathNavigation::canWalkAbove(
    int startX, int startY, int startZ, int sx, int sy, int sz, const Vec3& startPos, float goalDirX, float goalDirZ
) {
    const TilePos from(startX, startY, startZ);
    for (int xx = startX; xx < startX + sx; xx++) {
        for (int yy = startY; yy < startY + sy; yy++) {
            for (int zz = startZ; zz < startZ + sz; zz++) {
                const float dirX = xx + 0.5f - startPos.x;
                const float dirZ = zz + 0.5f - startPos.z;
                if (dirX * goalDirX + dirZ * goalDirZ < 0) continue;
                const int tile = level->getTile(xx, yy, zz);
                if (tile <= 0) continue;
                if (!Tile::tiles[tile]->isPathfindable(level, from, xx, yy, zz)) return false;
            }
        }
    }
    return true;
}
