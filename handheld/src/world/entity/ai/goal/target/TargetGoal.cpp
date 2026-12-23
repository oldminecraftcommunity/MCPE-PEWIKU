#include "TargetGoal.h"

#include "../../PathNavigation.h"
#include "../../Sensing.h"
#include "../../../PathfinderMob.h"
#include "../../../player/Player.h"
#include "../../../../../util/Mth.h"

constexpr int MaxUnseenTicks = 60;

TargetGoal::TargetGoal(PathfinderMob* mob, bool mustSee, bool mustReach)
    : mob(mob), mustSee(mustSee), mustReach(mustReach), reachCache(ReachUnknown), reachCacheTime(0), unseenTicks(0) {}

bool TargetGoal::canContinueToUse() {
    Mob* target = mob->getTarget();
    if (target == nullptr || !target->isAlive()) return false;

    const float range = mob->getFollowRange();
    if (mob->distanceToSqr(target) > range * range) return false;

    if (mustSee) {
        if (mob->getSensing()->canSee(target))
            unseenTicks = 0;
        else if (++unseenTicks > MaxUnseenTicks)
            return false;
    }

    return !(target->isPlayer() && ((Player*)target)->abilities.invulnerable);
}

void TargetGoal::start() {
    reachCache = ReachUnknown;
    reachCacheTime = 0;
    unseenTicks = 0;
}

void TargetGoal::stop() {
    mob->setTarget(nullptr);
}

bool TargetGoal::canAttack(Mob* mob, Mob* target, bool allowInvulnerable, bool mustSee) {
    if (target == nullptr || target == mob || !target->isAlive()) return false;
    if (!mob->canAttack(target)) return false;
    if (target->isPlayer() && !allowInvulnerable && ((Player*)target)->abilities.invulnerable) return false;
    return !mustSee || mob->getSensing()->canSee(target);
}

bool TargetGoal::canAttack(Mob* target, bool allowInvulnerable) {
    if (!canAttack(mob, target, allowInvulnerable, mustSee)) return false;
    if (!mob->isWithinRestriction(TilePos(Mth::floor(target->x), Mth::floor(target->y), Mth::floor(target->z))))
        return false;

    if (mustReach) {
        if (--reachCacheTime <= 0) reachCache = ReachUnknown;
        if (reachCache == ReachUnknown) reachCache = canReach(target) ? ReachCanReach : ReachCantReach;
        if (reachCache == ReachCantReach) return false;
    }
    return true;
}

// A path that ends within a tile and a half of the target, checked again in half a second
bool TargetGoal::canReach(Mob* target) {
    reachCacheTime = 10 + mob->random.nextInt(5);
    std::unique_ptr<Path> path = mob->getNavigation()->createPath(target);
    if (!path) return false;

    const Node* end = path->last();
    if (end == nullptr) return false;
    const int xd = end->x - Mth::floor(target->x);
    const int zd = end->z - Mth::floor(target->z);
    return xd * xd + zd * zd <= 2.25f;
}
