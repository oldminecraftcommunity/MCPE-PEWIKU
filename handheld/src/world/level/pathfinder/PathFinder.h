#ifndef NET_MINECRAFT_WORLD_LEVEL_PATHFINDER__PathFinder_H__
#define NET_MINECRAFT_WORLD_LEVEL_PATHFINDER__PathFinder_H__

//package net.minecraft.world.level.pathfinder;

#include "BinaryHeap.h"
#include "NodeTable.h"

class Entity;
class LevelSource;
class Path;
class TilePos;

// What a mob may walk through, as PathNavigation of 0.12 passes it on
struct PathOptions {
    bool canPassDoors = true;
    bool canOpenDoors = false;
    bool avoidWater = false;
    // Swims up to the surface instead of walking on the bottom
    bool canFloat = false;
};

class PathFinder
{
public:
    PathFinder();

    void setLevelSource(LevelSource* level);
    void setOptions(const PathOptions& options);

    bool findPath(Path& path, Entity* from, Entity* to, float maxDist);
    bool findPath(Path& path, Entity* from, int x, int y, int z, float maxDist);

private:
    // What isFree finds in the box a mob takes up
    enum PathType {
        TypeTrapdoor = -4,
        TypeFence = -3,
        TypeLava = -2,
        TypeWater = -1,
        TypeBlocked = 0,
        TypeOpen = 1,
        TypeWalkable = 2
    };

    bool findPath(Path& path, Entity* e, float xt, float yt, float zt, float maxDist);
    bool findPath(Path& path, Entity* e, Node* from, Node* to, const Node* size, float maxDist);
    Node* getStartNode(Entity* e, const Node* size);
    int getStartY(Entity* e);
    Node* getTargetNode(Entity* e, float xt, float yt, float zt);

    int getNeighbors(Entity* e, Node* pos, const Node* size, Node* target, float maxDist);
    Node* getNode(Entity* e, const TilePos& from, int x, int y, int z, const Node* size, int jumpSize);
    int isFree(Entity* e, const TilePos& from, int x, int y, int z, const Node* size);

    void reconstructPath(Path& path, Node* from, Node* to);

    // Without it a target out of reach costs a look at every node in range
    static constexpr int MaxVisitedNodes = 200;

    LevelSource* level;
    PathOptions options;

    BinaryHeap openSet;
    NodeTable nodes;
    Node* neighbors[4];
};

#endif /*NET_MINECRAFT_WORLD_LEVEL_PATHFINDER__PathFinder_H__*/
