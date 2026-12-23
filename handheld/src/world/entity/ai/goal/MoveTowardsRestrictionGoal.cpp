#include "MoveTowardsRestrictionGoal.h"

#include "../PathNavigation.h"
#include "../util/RandomPos.h"
#include "../../PathfinderMob.h"

MoveTowardsRestrictionGoal::MoveTowardsRestrictionGoal(PathfinderMob* mob, float speedModifier)
    : mob(mob), speedModifier(speedModifier) {
    setRequiredControlFlags(Control::MoveControlFlag);
}

bool MoveTowardsRestrictionGoal::canUse() {
    if (mob->isWithinRestriction()) return false;
    const TilePos& center = mob->getRestrictCenter();
    return RandomPos::getPosTowards(wanted, mob, 16, 7, Vec3((float)center.x, (float)center.y, (float)center.z));
}

bool MoveTowardsRestrictionGoal::canContinueToUse() {
    return !mob->getNavigation()->isDone();
}

void MoveTowardsRestrictionGoal::start() {
    mob->getNavigation()->moveTo(wanted.x, wanted.y, wanted.z, speedModifier);
}
