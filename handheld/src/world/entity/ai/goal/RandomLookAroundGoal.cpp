#include "RandomLookAroundGoal.h"

#include "../control/LookControl.h"
#include "../../Mob.h"
#include "../../../level/Level.h"
#include "../../../../util/Mth.h"

RandomLookAroundGoal::RandomLookAroundGoal(Mob* mob) : mob(mob), relX(0), relZ(0), lookTime(0) {
    setRequiredControlFlags(Control::MoveControlFlag | Control::LookControlFlag);
}

bool RandomLookAroundGoal::canUse() {
    return mob->level->random.nextFloat() < 0.02f;
}

bool RandomLookAroundGoal::canContinueToUse() {
    return lookTime >= 0;
}

void RandomLookAroundGoal::start() {
    const float angle = Mth::TWO_PI * mob->level->random.nextFloat();
    relX = Mth::cos(angle);
    relZ = Mth::sin(angle);
    lookTime = 20 + mob->level->random.nextInt(20);
}

void RandomLookAroundGoal::tick() {
    --lookTime;
    mob->getLookControl()->setLookAt(
        mob->x + relX, mob->y + mob->getHeadHeight(), mob->z + relZ, 10, (float)mob->getMaxHeadXRot()
    );
}
