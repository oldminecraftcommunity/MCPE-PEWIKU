#include "PanicGoal.h"

#include "../PathNavigation.h"
#include "../util/RandomPos.h"
#include "../../PathfinderMob.h"

PanicGoal::PanicGoal(PathfinderMob* mob, float speedModifier) : mob(mob), speedModifier(speedModifier) {
    setRequiredControlFlags(Control::MoveControlFlag);
}

bool PanicGoal::canUse() {
    if (mob->getLastHurtByMob() == nullptr && !mob->isOnFire()) return false;
    return RandomPos::getPos(wanted, mob, 5, 4);
}

bool PanicGoal::canContinueToUse() {
    return !mob->getNavigation()->isDone();
}

void PanicGoal::start() {
    mob->getNavigation()->moveTo(wanted.x, wanted.y, wanted.z, speedModifier);
}
