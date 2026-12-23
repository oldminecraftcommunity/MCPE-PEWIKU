#include "TemptGoal.h"

#include "../PathNavigation.h"
#include "../control/LookControl.h"
#include "../../animal/Animal.h"
#include "../../player/Inventory.h"
#include "../../player/Player.h"
#include "../../../level/Level.h"

constexpr float TemptRange = 10;
// The animal stops this close to the player
constexpr float NearDistanceSqr = 2.5f * 2.5f;
// After a player puts the food away, the animal ignores food for a while
constexpr int CalmDownTicks = 100;

TemptGoal::TemptGoal(Animal* animal, float speedModifier)
    : animal(animal),
      speedModifier(speedModifier),
      tempterId(0),
      calmDown(0),
      timeToRecalcPath(0),
      oldAvoidWater(false) {
    setRequiredControlFlags(Control::MoveControlFlag | Control::LookControlFlag);
}

bool TemptGoal::canUse() {
    if (calmDown > 0) {
        --calmDown;
        return false;
    }
    Player* player = animal->level->getNearestPlayer(animal, TemptRange);
    ItemInstance* item = player ? player->inventory->getSelected() : nullptr;
    if (item == nullptr || !animal->isFood(item)) return false;
    tempterId = player->entityId;
    return true;
}

bool TemptGoal::canContinueToUse() {
    return canUse();
}

void TemptGoal::start() {
    timeToRecalcPath = 0;
    PathNavigation* navigation = animal->getNavigation();
    oldAvoidWater = navigation->getAvoidWater();
    navigation->setAvoidWater(false);
}

void TemptGoal::stop() {
    tempterId = 0;
    PathNavigation* navigation = animal->getNavigation();
    navigation->stop();
    navigation->setAvoidWater(oldAvoidWater);
    calmDown = CalmDownTicks;
}

void TemptGoal::tick() {
    Player* player = getTempter();
    if (player == nullptr) return;
    animal->getLookControl()->setLookAt(player, 30, (float)animal->getMaxHeadXRot());

    --timeToRecalcPath;
    if (animal->distanceToSqr(player) < NearDistanceSqr) {
        animal->getNavigation()->stop();
    } else if (timeToRecalcPath <= 0) {
        timeToRecalcPath = 8 + animal->random.nextInt(4);
        animal->getNavigation()->moveTo(player, speedModifier);
    }
}

Player* TemptGoal::getTempter() {
    Entity* e = animal->level->getEntity(tempterId);
    return e && e->isPlayer() ? (Player*)e : nullptr;
}
