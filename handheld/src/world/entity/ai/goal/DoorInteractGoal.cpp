#include "DoorInteractGoal.h"

#include "../PathNavigation.h"
#include "../../Mob.h"
#include "../../../level/Level.h"
#include "../../../level/tile/DoorTile.h"
#include "../../../../util/Mth.h"

constexpr float DoorReach = 1.5f;

DoorInteractGoal::DoorInteractGoal(Mob* mob)
    : mob(mob), doorX(0), doorY(0), doorZ(0), doorTile(nullptr), passed(false), doorOpenDirX(0), doorOpenDirZ(0) {}

bool DoorInteractGoal::canUse() {
    if (!mob->horizontalCollision) return false;
    PathNavigation* navigation = mob->getNavigation();
    Path* path = navigation->getPath();
    if (path == nullptr || path->isDone() || !navigation->canOpenDoors()) return false;
    if (findDoorOnPath()) return true;

    doorX = Mth::floor(mob->x);
    doorY = Mth::floor(mob->y + 1);
    doorZ = Mth::floor(mob->z);
    doorTile = getDoorTile(doorX, doorY, doorZ);
    return doorTile != nullptr;
}

// A door within reach among the next two nodes
bool DoorInteractGoal::findDoorOnPath() {
    Path* path = mob->getNavigation()->getPath();
    const int end = Mth::Min(path->getIndex() + 2, path->getSize());
    for (int i = 0; i < end; ++i) {
        const Node* n = path->get(i);
        doorX = n->x;
        doorY = n->y + 1;
        doorZ = n->z;
        if (mob->distanceToSqr((float)doorX, mob->y, (float)doorZ) > DoorReach * DoorReach) continue;
        doorTile = getDoorTile(doorX, doorY, doorZ);
        if (doorTile != nullptr) return true;
    }
    return false;
}

bool DoorInteractGoal::canContinueToUse() {
    return !passed;
}

void DoorInteractGoal::start() {
    passed = false;
    doorOpenDirX = doorX + 0.5f - mob->x;
    doorOpenDirZ = doorZ + 0.5f - mob->z;
}

// Passed once the door is behind the mob
void DoorInteractGoal::tick() {
    const float newDoorDirX = doorX + 0.5f - mob->x;
    const float newDoorDirZ = doorZ + 0.5f - mob->z;
    if (doorOpenDirX * newDoorDirX + doorOpenDirZ * newDoorDirZ < 0) passed = true;
}

DoorTile* DoorInteractGoal::getDoorTile(int x, int y, int z) {
    const int tileId = mob->level->getTile(x, y, z);
    if (tileId != Tile::door_wood->id) return nullptr;
    return (DoorTile*)Tile::tiles[tileId];
}
