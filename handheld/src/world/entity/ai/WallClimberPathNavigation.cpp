#include "WallClimberPathNavigation.h"

#include "control/MoveControl.h"
#include "../Mob.h"
#include "../../../util/Mth.h"

static TilePos tilePosOf(float x, float y, float z) {
    return TilePos(Mth::floor(x), Mth::floor(y), Mth::floor(z));
}

WallClimberPathNavigation::WallClimberPathNavigation(Mob* mob, Level* level)
    : super(mob, level), destination(0, 0, 0), isSeeking(false) {}

std::unique_ptr<Path> WallClimberPathNavigation::createPath(float x, float y, float z) {
    destination = tilePosOf(x, y, z);
    isSeeking = true;
    return super::createPath(x, y, z);
}

std::unique_ptr<Path> WallClimberPathNavigation::createPath(Mob* target) {
    destination = tilePosOf(target->x, target->y, target->z);
    isSeeking = true;
    return super::createPath(target);
}

bool WallClimberPathNavigation::moveTo(Mob* target, float speed) {
    std::unique_ptr<Path> newPath = createPath(target);
    if (newPath) return super::moveTo(std::move(newPath), speed);

    destination = tilePosOf(target->x, target->y, target->z);
    isSeeking = true;
    this->speed = speed;
    return true;
}

void WallClimberPathNavigation::tick() {
    if (!isDone() || !isSeeking) {
        super::tick();
        return;
    }

    if (reachedDestination()) {
        isSeeking = false;
        return;
    }
    mob->getMoveControl()->setWantedPosition(destination.x + 0.5f, (float)destination.y, destination.z + 0.5f, speed);
}

// Within its width of the destination, or of the spot under it when the mob is higher
bool WallClimberPathNavigation::reachedDestination() const {
    const float reach = mob->bbWidth * mob->bbWidth;
    if (mob->distanceToSqr(destination.x + 0.5f, destination.y + 0.5f, destination.z + 0.5f) < reach) return true;
    if (mob->y <= destination.y) return false;
    return mob->distanceToSqr(destination.x + 0.5f, Mth::floor(mob->y) + 0.5f, destination.z + 0.5f) < reach;
}
