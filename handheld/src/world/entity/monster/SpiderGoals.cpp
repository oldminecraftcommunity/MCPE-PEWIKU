#include "SpiderGoals.h"

#include "Spider.h"

constexpr float DarkBrightness = 0.5f;

SpiderAttackGoal::SpiderAttackGoal(Spider* spider) : super(spider, 1.0f, true) {}

bool SpiderAttackGoal::canContinueToUse() {
    if (mob->getBrightness(1) >= DarkBrightness && mob->random.nextInt(100) == 0) {
        mob->setTarget(nullptr);
        return false;
    }
    return super::canContinueToUse();
}

float SpiderAttackGoal::getAttackReachSqr(Mob* target) {
    return 4 + target->bbWidth;
}

SpiderTargetGoal::SpiderTargetGoal(Spider* spider) : super(spider, 10, true) {}

bool SpiderTargetGoal::canUse() {
    return mob->getBrightness(1) < DarkBrightness && super::canUse();
}
