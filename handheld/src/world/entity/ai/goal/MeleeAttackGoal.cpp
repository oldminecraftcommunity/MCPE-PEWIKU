#include "MeleeAttackGoal.h"

#include "../PathNavigation.h"
#include "../Sensing.h"
#include "../control/LookControl.h"
#include "../../PathfinderMob.h"
#include "../../../level/Level.h"
#include "../../../../util/Mth.h"

constexpr int AttackInterval = 20;

MeleeAttackGoal::MeleeAttackGoal(PathfinderMob* mob, float speedModifier, bool trackTarget)
    : mob(mob),
      speedModifier(speedModifier),
      trackTarget(trackTarget),
      attackTime(AttackInterval),
      timeToRecalcPath(0),
      targetX(0),
      targetY(0),
      targetZ(0) {
    setRequiredControlFlags(Control::MoveControlFlag | Control::LookControlFlag);
}

bool MeleeAttackGoal::canUse() {
    Mob* target = mob->getTarget();
    if (target == nullptr || !target->isAlive()) return false;
    // A rider is carried to the target by its mount
    if (mob->isRiding()) return true;
    path = mob->getNavigation()->createPath(target);
    return path != nullptr;
}

bool MeleeAttackGoal::canContinueToUse() {
    Mob* target = mob->getTarget();
    if (target == nullptr || !target->isAlive()) return false;
    if (mob->isRiding()) return true;
    if (!trackTarget) return !mob->getNavigation()->isDone();
    return mob->isWithinRestriction(TilePos(Mth::floor(target->x), Mth::floor(target->y), Mth::floor(target->z)));
}

void MeleeAttackGoal::start() {
    if (path) mob->getNavigation()->moveTo(std::move(path), speedModifier);
    timeToRecalcPath = 0;
}

void MeleeAttackGoal::stop() {
    mob->getNavigation()->stop();
}

void MeleeAttackGoal::tick() {
    Mob* target = mob->getTarget();
    if (target == nullptr) return;
    mob->getLookControl()->setLookAt(target, 30, 30);

    const float distSqr = mob->distanceToSqr(target->x, target->bb.y0, target->z);
    --timeToRecalcPath;
    // The path delay counts only for a rider, as in 0.12
    if (!mob->isRiding() || timeToRecalcPath <= 0) updatePath(target, distSqr);
    attack(target, distSqr);
}

// Repaths as soon as the target moves a tile
void MeleeAttackGoal::updatePath(Mob* target, float distSqr) {
    if (!trackTarget && !mob->getSensing()->canSee(target)) return;

    const bool targetMoved = target->distanceToSqr(targetX, targetY, targetZ) >= 1;
    const bool neverSet = targetX == 0 && targetY == 0 && targetZ == 0;
    if (!neverSet && !targetMoved && mob->random.nextFloat() >= 0.05f) return;

    targetX = target->x;
    targetY = target->bb.y0;
    targetZ = target->z;
    timeToRecalcPath = 4 + mob->level->random.nextInt(7);
    if (distSqr > 32 * 32)
        timeToRecalcPath += 10;
    else if (distSqr > 16 * 16)
        timeToRecalcPath += 5;

    if (!mob->getNavigation()->moveTo(target, speedModifier)) timeToRecalcPath += 15;
}

float MeleeAttackGoal::getAttackReachSqr(Mob* target) {
    return mob->bbWidth * mob->bbWidth * 4 + target->bbWidth;
}

void MeleeAttackGoal::attack(Mob* target, float distSqr) {
    attackTime = Mth::Max(attackTime - 1, 0);
    if (distSqr > getAttackReachSqr(target) || attackTime > 0) return;

    attackTime = AttackInterval;
    if (mob->getCarriedItem() != nullptr) mob->swing();
    mob->doHurtTarget(target);
}
