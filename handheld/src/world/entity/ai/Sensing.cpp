#include "Sensing.h"

#include "../Mob.h"

Sensing::Sensing(Mob* mob) : mob(mob) {}

void Sensing::tick() {
    seen.clear();
    unseen.clear();
}

bool Sensing::canSee(Entity* target) {
    if (seen.count(target)) return true;
    if (unseen.count(target)) return false;

    const bool canSee = mob->canSee(target);
    if (canSee)
        seen.insert(target);
    else
        unseen.insert(target);
    return canSee;
}
