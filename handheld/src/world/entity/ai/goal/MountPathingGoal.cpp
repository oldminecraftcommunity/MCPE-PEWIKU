#include "MountPathingGoal.h"

#include "../PathNavigation.h"
#include "../Sensing.h"
#include "../control/LookControl.h"
#include "../../EntityTypes.h"
#include "../../PathfinderMob.h"
#include "../../../level/Level.h"

MountPathingGoal::MountPathingGoal(PathfinderMob* mount, float speedModifier, bool trackTarget)
    : mount(mount), speedModifier(speedModifier), trackTarget(trackTarget), targetId(0), timeToRecalcPath(0) {
    setRequiredControlFlags(Control::MoveControlFlag | Control::LookControlFlag);
}

bool MountPathingGoal::canUse() {
    Mob* target = getRiderTarget();
    if (target == nullptr) return false;
    targetId = target->entityId;
    resetRecalcDelay();
    return mount->getNavigation()->moveTo(target, speedModifier);
}

bool MountPathingGoal::canContinueToUse() {
    if (getRiderTarget() == nullptr) return false;
    Mob* target = getTarget();
    if (target == nullptr || !target->isAlive()) return false;
    return trackTarget || !mount->getNavigation()->isDone();
}

void MountPathingGoal::start() {
    timeToRecalcPath = 0;
}

void MountPathingGoal::stop() {
    targetId = 0;
    mount->getNavigation()->stop();
}

void MountPathingGoal::tick() {
    Mob* target = getTarget();
    if (target == nullptr) return;
    mount->getLookControl()->setLookAt(target, 30, 30);
    if (!trackTarget && !mount->getSensing()->canSee(target)) return;
    if (--timeToRecalcPath > 0) return;

    resetRecalcDelay();
    const float reachSqr = mount->bbWidth * mount->bbWidth * 4 + target->bbWidth;
    if (mount->distanceToSqr(target->x, target->bb.y0, target->z) >= reachSqr) {
        mount->getNavigation()->moveTo(target, speedModifier);
    }
}

Mob* MountPathingGoal::getRiderTarget() {
    Entity* rider = mount->getRider();
    if (rider == nullptr || rider->getCreatureBaseType() != MobTypes::BaseEnemy) return nullptr;
    return ((Mob*)rider)->getTarget();
}

Mob* MountPathingGoal::getTarget() {
    Entity* e = mount->level->getEntity(targetId);
    return e && e->isMob() ? (Mob*)e : nullptr;
}

void MountPathingGoal::resetRecalcDelay() {
    timeToRecalcPath = 4 + mount->level->random.nextInt(7);
}
