#include "SwellGoal.h"

#include "../PathNavigation.h"
#include "../Sensing.h"
#include "../../monster/Creeper.h"

constexpr float StartDistance = 3;
constexpr float KeepDistance = 7;

SwellGoal::SwellGoal(Creeper* creeper) : creeper(creeper) {
    setRequiredControlFlags(Control::MoveControlFlag);
}

bool SwellGoal::canUse() {
    if (creeper->getSwellDir() > 0) return true;
    Mob* target = creeper->getTarget();
    return target != nullptr && creeper->distanceToSqr(target) < StartDistance * StartDistance;
}

void SwellGoal::start() {
    creeper->getNavigation()->stop();
}

void SwellGoal::tick() {
    Mob* target = creeper->getTarget();
    const bool keepSwelling = target != nullptr && creeper->distanceToSqr(target) <= KeepDistance * KeepDistance &&
                              creeper->getSensing()->canSee(target);
    creeper->setSwellDir(keepSwelling ? 1 : -1);
}
