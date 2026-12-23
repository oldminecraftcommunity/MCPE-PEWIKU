#include "RestrictSunGoal.h"

#include "../PathNavigation.h"
#include "../../PathfinderMob.h"
#include "../../../level/Level.h"

RestrictSunGoal::RestrictSunGoal(PathfinderMob* mob) : mob(mob) {}

bool RestrictSunGoal::canUse() {
    return mob->level->isDay();
}

void RestrictSunGoal::start() {
    mob->getNavigation()->setAvoidSun(true);
}

void RestrictSunGoal::stop() {
    mob->getNavigation()->setAvoidSun(false);
}
