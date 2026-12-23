#include "FollowParentGoal.h"

#include "../PathNavigation.h"
#include "../../animal/Animal.h"
#include "../../../level/Level.h"

// It follows from 3 blocks away, and gives up past 16
constexpr float NearDistanceSqr = 3 * 3;
constexpr float FarDistanceSqr = 16 * 16;
constexpr int RecalcInterval = 10;

FollowParentGoal::FollowParentGoal(Animal* animal, float speedModifier)
    : animal(animal), speedModifier(speedModifier), parentId(0), timeToRecalcPath(0) {}

bool FollowParentGoal::canUse() {
    if (animal->getAge() >= 0) return false;
    Animal* parent = animal->findNearestOfKind(8, 4, [](Animal& other) { return other.getAge() >= 0; });
    if (parent == nullptr || animal->distanceToSqr(parent) < NearDistanceSqr) return false;
    parentId = parent->entityId;
    return true;
}

bool FollowParentGoal::canContinueToUse() {
    Animal* parent = getParent();
    if (parent == nullptr || !parent->isAlive()) return false;
    const float distSqr = animal->distanceToSqr(parent);
    return distSqr >= NearDistanceSqr && distSqr <= FarDistanceSqr;
}

void FollowParentGoal::start() {
    timeToRecalcPath = 0;
}

void FollowParentGoal::stop() {
    parentId = 0;
}

void FollowParentGoal::tick() {
    if (--timeToRecalcPath > 0) return;
    timeToRecalcPath = RecalcInterval;
    if (Animal* parent = getParent()) animal->getNavigation()->moveTo(parent, speedModifier);
}

Animal* FollowParentGoal::getParent() {
    Entity* e = animal->level->getEntity(parentId);
    return e && e->isMob() ? (Animal*)e : nullptr;
}
