#include "FloatGoal.h"

#include "../PathNavigation.h"
#include "../control/JumpControl.h"
#include "../../Mob.h"
#include "../../../level/Level.h"

FloatGoal::FloatGoal(Mob* mob) : mob(mob) {
    setRequiredControlFlags(Control::JumpControlFlag);
    mob->getNavigation()->setCanFloat(true);
}

bool FloatGoal::canUse() {
    return mob->isInWater() || mob->isInLava();
}

void FloatGoal::tick() {
    if (mob->level->random.nextFloat() < 0.8f) mob->getJumpControl()->jump();
}
