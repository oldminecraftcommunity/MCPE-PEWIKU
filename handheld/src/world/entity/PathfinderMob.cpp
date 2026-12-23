#include "PathfinderMob.h"

#include "ai/PathNavigation.h"
#include "ai/Sensing.h"
#include "ai/control/BodyControl.h"
#include "ai/control/JumpControl.h"
#include "ai/control/LookControl.h"
#include "ai/control/MoveControl.h"
#include "ai/goal/GoalSelector.h"
#include "../level/Level.h"
#include "../../util/Mth.h"

constexpr float NoRestriction = -1;

PathfinderMob::PathfinderMob(Level* level) : super(level), restrictCenter(0, 0, 0), restrictRadius(NoRestriction) {
    moveControl.reset(new MoveControl(this));
    jumpControl.reset(new JumpControl(this));
    lookControl.reset(new LookControl(this));
    bodyControl.reset(new BodyControl(this));
    navigation.reset(new PathNavigation(this, level));
    sensing.reset(new Sensing(this));
    goalSelector.reset(new GoalSelector());
    targetSelector.reset(new GoalSelector());
}

PathfinderMob::~PathfinderMob() = default;

bool PathfinderMob::canSpawn() {
    return super::canSpawn() && getWalkTargetValue(Mth::floor(x), Mth::floor(bb.y0), Mth::floor(z)) >= 0;
}

float PathfinderMob::getWalkTargetValue(int x, int y, int z) {
    return 0;
}

int PathfinderMob::getNoActionTime() {
    return noActionTime;
}

bool PathfinderMob::useNewAi() {
    return true;
}

void PathfinderMob::restrictTo(const TilePos& center, float radius) {
    restrictCenter = center;
    restrictRadius = radius;
}

void PathfinderMob::clearRestriction() {
    restrictRadius = NoRestriction;
}

bool PathfinderMob::hasRestriction() const {
    return restrictRadius != NoRestriction;
}

bool PathfinderMob::isWithinRestriction() {
    return isWithinRestriction(TilePos(Mth::floor(x), Mth::floor(y), Mth::floor(z)));
}

bool PathfinderMob::isWithinRestriction(const TilePos& pos) const {
    if (!hasRestriction()) return true;
    const float dx = (float)(restrictCenter.x - pos.x);
    const float dy = (float)(restrictCenter.y - pos.y);
    const float dz = (float)(restrictCenter.z - pos.z);
    return dx * dx + dy * dy + dz * dz < restrictRadius * restrictRadius;
}

const TilePos& PathfinderMob::getRestrictCenter() const {
    return restrictCenter;
}

float PathfinderMob::getRestrictRadius() const {
    return restrictRadius;
}
