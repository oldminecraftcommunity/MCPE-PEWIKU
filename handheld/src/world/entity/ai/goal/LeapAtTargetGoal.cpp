#include "LeapAtTargetGoal.h"

#include "../../Mob.h"
#include "../../../../util/Mth.h"

LeapAtTargetGoal::LeapAtTargetGoal(Mob* mob, float yd, bool mustBeOnGround)
    : mob(mob), yd(yd), mustBeOnGround(mustBeOnGround) {
    setRequiredControlFlags(Control::MoveControlFlag | Control::JumpControlFlag);
}

bool LeapAtTargetGoal::canUse() {
    Mob* target = mob->getTarget();
    if (target == nullptr) return false;
    const float distSqr = mob->distanceToSqr(target);
    if (distSqr < 2 * 2 || distSqr > 4 * 4) return false;
    if (mustBeOnGround && !mob->onGround) return false;
    return mob->random.nextInt(5) == 0;
}

bool LeapAtTargetGoal::canContinueToUse() {
    return !mob->onGround;
}

void LeapAtTargetGoal::start() {
    Mob* target = mob->getTarget();
    if (target == nullptr) return;
    const float xd = target->x - mob->x;
    const float zd = target->z - mob->z;
    const float dist = Mth::sqrt(xd * xd + zd * zd);
    if (dist <= 0) return;
    mob->xd += xd / dist * 0.4f + mob->xd * 0.2f;
    mob->zd += zd / dist * 0.4f + mob->zd * 0.2f;
    mob->yd = yd;
}
