#include "Animal.h"

#include "../EntityEvent.h"
#include "../MobFactory.h"
#include "../ai/goal/BreedGoal.h"
#include "../ai/goal/FloatGoal.h"
#include "../ai/goal/FollowParentGoal.h"
#include "../ai/goal/GoalSelector.h"
#include "../ai/goal/LookAtPlayerGoal.h"
#include "../ai/goal/PanicGoal.h"
#include "../ai/goal/RandomLookAroundGoal.h"
#include "../ai/goal/RandomStrollGoal.h"
#include "../ai/goal/TemptGoal.h"
#include "../player/Inventory.h"
#include "../player/Player.h"
#include "../../item/Item.h"
#include "../../item/ItemInstance.h"
#include "../../level/Level.h"
#include "../../level/tile/Tile.h"
#include "../../../nbt/Tag.h"

constexpr int InLoveTicks = 600;
// While in love, a heart rises every so many ticks
constexpr int HeartInterval = 16;
constexpr int HeartBurst = 7;

Animal::Animal(Level* level) : super(level), inLove(0) {}

void Animal::addAnimalGoals(float panicSpeed, float temptSpeed, float strollSpeed) {
    goalSelector->addGoal(0, new FloatGoal(this));
    goalSelector->addGoal(2, new PanicGoal(this, panicSpeed));
    goalSelector->addGoal(3, new BreedGoal(this, 1.0f));
    goalSelector->addGoal(4, new TemptGoal(this, temptSpeed));
    goalSelector->addGoal(5, new FollowParentGoal(this, 1.1f));
    goalSelector->addGoal(7, new RandomStrollGoal(this, strollSpeed));
    goalSelector->addGoal(8, new LookAtPlayerGoal(this, 6, 0.02f));
    goalSelector->addGoal(9, new RandomLookAroundGoal(this));
}

bool Animal::canSpawn() {
    int xt = Mth::floor(x);
    int yt = Mth::floor(bb.y0);
    int zt = Mth::floor(z);
    return level->getTile(xt, yt - 1, zt) == ((Tile*)Tile::grass)->id && level->getRawBrightness(xt, yt, zt) > 8 &&
           super::canSpawn();
}

int Animal::getAmbientSoundInterval() {
    return 12 * SharedConstants::TicksPerSecond;
}

int Animal::getCreatureBaseType() const {
    return MobTypes::BaseCreature;
}

bool Animal::removeWhenFarAway() {
    return false;
}

float Animal::getWalkTargetValue(int x, int y, int z) {
    if (level->getTile(x, y - 1, z) == ((Tile*)Tile::grass)->id) return 10;
    return level->getBrightness(x, y, z) - 0.5f;
}

void Animal::aiStep() {
    super::aiStep();

    if (level->isClientSide) {
        if (!getAgableFlag(DATAFLAG_INLOVE))
            inLove = 0;
        else if (inLove == 0)
            inLove = InLoveTicks;
    } else if (getAge() != 0) {
        inLove = 0;
    }
    if (inLove > 0 && --inLove % HeartInterval == 0) spawnHearts(1);
    if (!level->isClientSide) setAgableFlag(DATAFLAG_INLOVE, inLove > 0);
}

bool Animal::hurt(const DamageSource& source, int dmg) {
    if (!level->isClientSide) resetLove();
    return super::hurt(source, dmg);
}

void Animal::handleEntityEvent(char id) {
    if (id == EntityEvent::IN_LOVE_HEARTS)
        spawnHearts(HeartBurst);
    else
        super::handleEntityEvent(id);
}

bool Animal::interact(Player* player) {
    ItemInstance* item = player->inventory->getSelected();
    if (item && isFood(item) && getAge() == 0) {
        // Player::interact empties the slot, or keeps the stack in creative
        item->count--;
        if (!level->isClientSide) setInLove();
        return true;
    }
    return super::interact(player);
}

bool Animal::isFood(const ItemInstance* item) {
    return item->id == Item::wheat->id;
}

bool Animal::isInLove() {
    return level->isClientSide ? getAgableFlag(DATAFLAG_INLOVE) : inLove > 0;
}

void Animal::setInLove() {
    inLove = InLoveTicks;
    setAgableFlag(DATAFLAG_INLOVE, true);
    showLoveHearts();
}

void Animal::resetLove() {
    inLove = 0;
    setAgableFlag(DATAFLAG_INLOVE, false);
}

Animal* Animal::getBreedOffspring(Animal* partner) {
    return (Animal*)MobFactory::CreateMob(getEntityTypeId(), level);
}

bool Animal::canMate(Animal* other) {
    return other != this && other->getEntityTypeId() == getEntityTypeId() && isInLove() && other->isInLove();
}

Animal* Animal::findNearestOfKind(float xzRange, float yRange, const std::function<bool(Animal&)>& accept) {
    EntityList others;
    level->getEntitiesOfType(getEntityTypeId(), bb.grow(xzRange, yRange, xzRange), others);

    Animal* nearest = nullptr;
    float nearestDistSqr = 0;
    for (unsigned int i = 0; i < others.size(); ++i) {
        Animal* other = (Animal*)others[i];
        if (other == this || !other->isAlive() || !accept(*other)) continue;
        const float distSqr = distanceToSqr(other);
        if (nearest && distSqr >= nearestDistSqr) continue;
        nearest = other;
        nearestDistSqr = distSqr;
    }
    return nearest;
}

void Animal::showLoveHearts() {
    spawnHearts(HeartBurst);
    level->broadcastEntityEvent(this, EntityEvent::IN_LOVE_HEARTS);
}

void Animal::spawnHearts(int count) {
    for (int i = 0; i < count; ++i) {
        const float xa = random.nextGaussian() * 0.02f;
        const float ya = random.nextGaussian() * 0.02f;
        const float za = random.nextGaussian() * 0.02f;
        level->addParticle(
            "heart", x + random.nextFloat() * bbWidth * 2 - bbWidth, y + 0.5f + random.nextFloat() * bbHeight,
            z + random.nextFloat() * bbWidth * 2 - bbWidth, xa, ya, za
        );
    }
}

void Animal::addAdditonalSaveData(CompoundTag& tag) {
    super::addAdditonalSaveData(tag);
    tag.putInt("InLove", inLove);
}

void Animal::readAdditionalSaveData(const CompoundTag& tag) {
    super::readAdditionalSaveData(tag);
    inLove = tag.getInt("InLove");
}
