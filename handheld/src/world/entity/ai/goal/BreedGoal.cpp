#include "BreedGoal.h"

#include "../PathNavigation.h"
#include "../control/LookControl.h"
#include "../../animal/Animal.h"
#include "../../../level/Level.h"

constexpr float PartnerRange = 8;
constexpr int LoveTicks = 60;
constexpr float BreedDistance = 3;
// Ages: the parents rest before they can breed again, the baby grows up
constexpr int ParentRestAge = 6000;
constexpr int BabyAge = -24000;

BreedGoal::BreedGoal(Animal* animal, float speedModifier)
    : animal(animal), speedModifier(speedModifier), partnerId(0), loveTime(0) {
    setRequiredControlFlags(Control::MoveControlFlag | Control::LookControlFlag);
}

bool BreedGoal::canUse() {
    if (!animal->isInLove()) return false;
    Animal* self = animal;
    Animal* partner =
        animal->findNearestOfKind(PartnerRange, PartnerRange, [self](Animal& other) { return self->canMate(&other); });
    partnerId = partner ? partner->entityId : 0;
    return partner != nullptr;
}

bool BreedGoal::canContinueToUse() {
    Animal* partner = getPartner();
    return partner && partner->isAlive() && partner->isInLove() && loveTime < LoveTicks;
}

void BreedGoal::stop() {
    partnerId = 0;
    loveTime = 0;
}

void BreedGoal::tick() {
    Animal* partner = getPartner();
    if (partner == nullptr) return;
    animal->getLookControl()->setLookAt(partner, 10, (float)animal->getMaxHeadXRot());
    animal->getNavigation()->moveTo(partner, speedModifier);
    ++loveTime;
    if (loveTime >= LoveTicks && animal->distanceTo(partner) < BreedDistance) breed(*partner);
}

Animal* BreedGoal::getPartner() {
    Entity* e = animal->level->getEntity(partnerId);
    return e && e->isMob() ? (Animal*)e : nullptr;
}

// The baby keeps the looks it is given: 0.12.3 also ran the spawn setup on it, which gave lambs a random color
void BreedGoal::breed(Animal& partner) {
    Animal* baby = animal->getBreedOffspring(&partner);
    if (baby == nullptr) return;

    animal->setAge(ParentRestAge);
    partner.setAge(ParentRestAge);
    animal->resetLove();
    partner.resetLove();

    baby->setAge(BabyAge);
    baby->moveTo(animal->x, animal->y, animal->z, 0, 0);
    animal->level->addEntity(baby);
    animal->showLoveHearts();
}
