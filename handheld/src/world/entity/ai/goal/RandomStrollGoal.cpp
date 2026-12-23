#include "RandomStrollGoal.h"

#include "../PathNavigation.h"
#include "../util/RandomPos.h"
#include "../../PathfinderMob.h"

constexpr int MaxNoActionTime = 100;
constexpr int Interval = 120;

RandomStrollGoal::RandomStrollGoal(PathfinderMob* mob, float speedModifier) : mob(mob), speedModifier(speedModifier) {
    setRequiredControlFlags(Control::MoveControlFlag);
}

bool RandomStrollGoal::canUse() {
    if (mob->getNoActionTime() >= MaxNoActionTime) return false;
    if (mob->random.nextInt(Interval) != 0) return false;
    return RandomPos::getPos(wanted, mob, 10, 7);
}

bool RandomStrollGoal::canContinueToUse() {
    return !mob->getNavigation()->isDone();
}

void RandomStrollGoal::start() {
    mob->getNavigation()->moveTo(wanted.x, wanted.y, wanted.z, speedModifier);
}
