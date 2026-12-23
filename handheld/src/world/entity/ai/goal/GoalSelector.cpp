#include "GoalSelector.h"

#include <algorithm>

GoalSelector::InternalGoal::InternalGoal(int prio, Goal* goal)
    : goal(goal), prio(prio), isUsing(false), toStart(false) {}

// Goals are kept in priority order; one of the same priority goes after those already there
void GoalSelector::addGoal(int prio, Goal* goal) {
    std::vector<InternalGoal>::iterator place =
        std::upper_bound(goals.begin(), goals.end(), prio, [](int prio, const InternalGoal& other) {
            return prio < other.prio;
        });
    goals.insert(place, InternalGoal(prio, goal));
}

// Goals stop and get chosen in one pass; the chosen ones start and all running ones tick in a second
void GoalSelector::tick() {
    for (unsigned int i = 0; i < goals.size(); ++i) {
        InternalGoal& ig = goals[i];
        if (ig.isUsing) {
            if (canUseInSystem(ig) && ig.goal->canContinueToUse()) continue;
            ig.goal->stop();
            ig.isUsing = false;
        }
        if (canUseInSystem(ig) && ig.goal->canUse()) {
            ig.isUsing = true;
            ig.toStart = true;
        }
    }

    for (unsigned int i = 0; i < goals.size(); ++i) {
        InternalGoal& ig = goals[i];
        if (ig.toStart) {
            ig.toStart = false;
            ig.goal->start();
        }
        if (ig.isUsing) ig.goal->tick();
    }
}

bool GoalSelector::canUseInSystem(const InternalGoal& goal) const {
    for (unsigned int i = 0; i < goals.size(); ++i) {
        const InternalGoal& other = goals[i];
        if (&other == &goal || !other.isUsing) continue;
        if (goal.prio >= other.prio) {
            if (!canCoExist(goal, other)) return false;
        } else if (!other.goal->canInterrupt()) {
            return false;
        }
    }
    return true;
}

bool GoalSelector::canCoExist(const InternalGoal& a, const InternalGoal& b) {
    return (a.goal->getRequiredControlFlags() & b.goal->getRequiredControlFlags()) == 0;
}
