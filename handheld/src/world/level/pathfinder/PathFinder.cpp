#include "PathFinder.h"

#include <vector>

#include "Path.h"
#include "../LevelSource.h"
#include "../TilePos.h"
#include "../material/Material.h"
#include "../tile/FenceGateTile.h"
#include "../tile/Tile.h"
#include "../../entity/Entity.h"
#include "../../../util/Mth.h"

constexpr int MaxFall = 3;

PathFinder::PathFinder() : level(nullptr) {
    static_assert(MaxVisitedNodes * 4 * (MaxFall + 1) + 2 <= NodeTable::MaxNodes, "a search may not outgrow the table");
}

void PathFinder::setLevelSource(LevelSource* level) {
    this->level = level;
}

void PathFinder::setOptions(const PathOptions& options) {
    this->options = options;
}

bool PathFinder::findPath(Path& path, Entity* from, Entity* to, float maxDist) {
    return findPath(path, from, to->x, to->bb.y0, to->z, maxDist);
}

bool PathFinder::findPath(Path& path, Entity* from, int x, int y, int z, float maxDist) {
    return findPath(path, from, x + 0.5f, y + 0.01f, z + 0.5f, maxDist);
}

bool PathFinder::findPath(Path& path, Entity* e, float xt, float yt, float zt, float maxDist) {
    nodes.clear();

    const bool avoidWater = options.avoidWater;
    const Node size(Mth::floor(e->bbWidth + 1), Mth::floor(e->bbHeight + 1), Mth::floor(e->bbWidth + 1));
    Node* from = getStartNode(e, &size);
    Node* to = getTargetNode(e, xt, yt, zt);
    const bool found = findPath(path, e, from, to, &size, maxDist);
    options.avoidWater = avoidWater;
    return found;
}

// The low corner of the mob's box. When a fence or a wall is there, another place
// that the box covers, so that the mob does not walk into it (MCPE-6322)
Node* PathFinder::getStartNode(Entity* e, const Node* size) {
    const int y = getStartY(e);
    const int xs[] = {Mth::floor(e->bb.x0), Mth::floor(e->bb.x1) - size->x + 1};
    const int zs[] = {Mth::floor(e->bb.z0), Mth::floor(e->bb.z1) - size->z + 1};
    for (int x : xs)
        for (int z : zs)
            if (isFree(e, TilePos(x, y, z), x, y, z, size) >= TypeOpen) return nodes.get(x, y, z);
    return nodes.get(xs[0], y, zs[0]);
}

// A floating mob starts from the water surface and may swim there
int PathFinder::getStartY(Entity* e) {
    if (!options.canFloat || !e->isInWater()) return (int)e->bb.y0;

    const int x = Mth::floor(e->x);
    const int z = Mth::floor(e->z);
    int y = (int)e->bb.y0;
    int tileId = level->getTile(x, y, z);
    while (tileId == Tile::water->id || tileId == Tile::calmWater->id) {
        ++y;
        tileId = level->getTile(x, y, z);
    }
    options.avoidWater = false;
    return y;
}

// The target, or a tile around or under it that stands on something
Node* PathFinder::getTargetNode(Entity* e, float xt, float yt, float zt) {
    const int x0 = Mth::floor(xt - e->bbWidth / 2);
    const int y0 = Mth::floor(yt);
    const int z0 = Mth::floor(zt - e->bbWidth / 2);
    if (level->getTile(x0, y0 - 1, z0) != 0) return nodes.get(x0, y0, z0);

    const int x1 = Mth::floor(xt + e->bbWidth / 2);
    const int z1 = Mth::floor(zt + e->bbWidth / 2);
    for (int x = x1; x >= x0; --x)
        for (int z = z1; z >= z0; --z)
            if (level->getTile(x, y0 - 1, z) != 0) return nodes.get(x, y0, z);

    int y = y0;
    while (level->getTile(x0, y - 1, z0) == 0 && y > 0)
        --y;
    return nodes.get(x0, y, z0);
}

// A* from `from` to `to`; without a way there or with a far one, the path ends at the closest node
bool PathFinder::findPath(Path& path, Entity* e, Node* from, Node* to, const Node* size, float maxDist) {
    from->g = 0;
    from->h = from->distanceTo(to);
    from->f = from->h;

    openSet.clear();
    openSet.insert(from);

    Node* closest = from;
    for (int visited = 0; visited < MaxVisitedNodes && !openSet.isEmpty(); ++visited) {
        Node* x = openSet.pop();
        if (*x == *to) {
            reconstructPath(path, from, to);
            return true;
        }

        if (x->distanceTo(to) < closest->distanceTo(to)) closest = x;
        x->closed = true;

        const int neighborCount = getNeighbors(e, x, size, to, maxDist);
        for (int i = 0; i < neighborCount; i++) {
            Node* y = neighbors[i];
            const float g = x->g + x->distanceTo(y);
            if (y->inOpenSet() && g >= y->g) continue;

            y->cameFrom = x;
            y->g = g;
            y->h = y->distanceTo(to);
            if (y->inOpenSet()) {
                openSet.changeCost(y, y->g + y->h);
            } else {
                y->f = y->g + y->h;
                openSet.insert(y);
            }
        }
    }

    if (closest == from) return false;
    reconstructPath(path, from, closest);
    return true;
}

int PathFinder::getNeighbors(Entity* e, Node* pos, const Node* size, Node* target, float maxDist) {
    const TilePos from(pos->x, pos->y, pos->z);
    const int jumpSize = isFree(e, from, pos->x, pos->y + 1, pos->z, size) == TypeOpen ? 1 : 0;

    Node* candidates[4] = {
        getNode(e, from, pos->x, pos->y, pos->z + 1, size, jumpSize),
        getNode(e, from, pos->x - 1, pos->y, pos->z, size, jumpSize),
        getNode(e, from, pos->x + 1, pos->y, pos->z, size, jumpSize),
        getNode(e, from, pos->x, pos->y, pos->z - 1, size, jumpSize)
    };

    int count = 0;
    for (int i = 0; i < 4; ++i) {
        Node* n = candidates[i];
        if (n != nullptr && !n->closed && n->distanceTo(target) < maxDist) neighbors[count++] = n;
    }
    return count;
}

// The node a mob reaches stepping to (x, y, z): straight, one tile up, or after a short fall
Node* PathFinder::getNode(Entity* e, const TilePos& from, int x, int y, int z, const Node* size, int jumpSize) {
    const int type = isFree(e, from, x, y, z, size);
    if (type == TypeWalkable) return nodes.get(x, y, z);

    Node* best = nullptr;
    if (type == TypeOpen) best = nodes.get(x, y, z);
    if (best == nullptr && jumpSize > 0 && type != TypeFence && type != TypeTrapdoor &&
        isFree(e, from, x, y + jumpSize, z, size) == TypeOpen) {
        y += jumpSize;
        best = nodes.get(x, y, z);
    }
    if (best == nullptr) return nullptr;

    int drop = 0;
    int below = 0;
    while (y > 0) {
        below = isFree(e, from, x, y - 1, z, size);
        if (options.avoidWater && below == TypeWater) return nullptr;
        if (below != TypeOpen) break;
        if (drop++ >= MaxFall) return nullptr;
        if (--y > 0) best = nodes.get(x, y, z);
    }
    if (below == TypeLava) return nullptr;
    return best;
}

int PathFinder::isFree(Entity* e, const TilePos& from, int x, int y, int z, const Node* size) {
    bool walkable = false;
    for (int xx = x; xx < x + size->x; xx++) {
        for (int yy = y; yy < y + size->y; yy++) {
            for (int zz = z; zz < z + size->z; zz++) {
                const int tileId = level->getTile(xx, yy, zz);
                if (tileId <= 0) continue;

                if (tileId == Tile::trapdoor->id) {
                    walkable = true;
                } else if (tileId == Tile::water->id || tileId == Tile::calmWater->id) {
                    if (options.avoidWater) return TypeWater;
                    walkable = true;
                } else if (!options.canPassDoors && tileId == Tile::door_wood->id) {
                    return TypeBlocked;
                }

                Tile* tile = Tile::tiles[tileId];
                if (tile->isPathfindable(level, from, xx, yy, zz)) continue;
                if (options.canOpenDoors && tileId == Tile::door_wood->id) continue;

                const int shape = tile->getRenderShape();
                if (shape == Tile::SHAPE_FENCE) return TypeFence;
                if (shape == Tile::SHAPE_FENCE_GATE) {
                    if (FenceGateTile::isOpen(level->getData(xx, yy, zz))) continue;
                    return TypeFence;
                }
                if (tileId == Tile::trapdoor->id) return TypeTrapdoor;
                if (tile->material != Material::lava) return TypeBlocked;
                if (!e->isInLava()) return TypeLava;
            }
        }
    }
    return walkable ? TypeWalkable : TypeOpen;
}

void PathFinder::reconstructPath(Path& path, Node* from, Node* to) {
    int count = 1;
    for (Node* n = to; n->cameFrom != nullptr; n = n->cameFrom)
        count++;

    std::vector<Node*> route(count);
    Node* n = to;
    for (int i = count - 1; i >= 0; --i) {
        route[i] = n;
        n = n->cameFrom;
    }
    path.copyNodes(&route[0], count);
}
