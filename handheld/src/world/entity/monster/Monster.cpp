#include "Monster.h"

#include "../ai/goal/GoalSelector.h"
#include "../ai/goal/target/SavedTargetGoal.h"
#include "../../level/Level.h"
#include "../../item/ArmorItem.h"
#include "../../item/ItemInstance.h"
#include "../../Difficulty.h"
#include "../../../nbt/Tag.h"
#include "../../../util/Mth.h"

Monster::Monster(Level* level) : super(level), attackDamage(2), fireCheckTick(0), nightly(false) {
    entityRendererId = ER_HUMANOID_RENDERER;
    // Before the goals of the kinds, which start from 1 too
    targetSelector->addGoal(1, new SavedTargetGoal(this, savedTarget));
}

// A monster in bright light idles faster, so it despawns sooner
void Monster::aiStep() {
    updateAttackAnim();
    if (getBrightness(1) > 0.5f) noActionTime += 2;
    super::aiStep();
}

void Monster::tick() {
    super::tick();
    if (!level->isClientSide && level->difficulty == Difficulty::PEACEFUL) leavePeacefulLevel();
}

void Monster::leavePeacefulLevel() {
    remove();
}

static bool isDarkAt(Level* level, float x, float y, float z) {
    return level->getRawBrightness(Mth::floor(x), Mth::floor(y), Mth::floor(z)) <= Monster::MaxSpawnBrightness;
}

bool Monster::canSpawn() {
    return isDarkAt(level, x, y, z) && super::canSpawn();
}

void Monster::setNightly() {
    nightly = true;
}

bool Monster::isSurfaceMob() {
    return nightly;
}

bool Monster::shouldDespawn() {
    if (isPersistent() || (nightly && level->difficulty == Difficulty::NIGHTMARE)) return false;
    return !isDarkAt(level, x, y, z) || (nightly && level->isDay()) || isInWater();
}

void Monster::burnInDaylight() {
    if (fireImmune || !(++fireCheckTick & 1)) return;
    if (level->isClientSide || !level->isDay() || isBaby()) return;

    const float br = getBrightness(1) - level->skyDarken / (float)Level::MAX_BRIGHTNESS;
    if (br <= 0.5f || isOnFire()) return;
    if (!level->canSeeSky(Mth::floor(x), Mth::floor(y), Mth::floor(z))) return;
    if (getArmor(ArmorItem::SLOT_HEAD) != nullptr) return;
    setOnFire(8);
}

void Monster::setTarget(Mob* mob) {
    super::setTarget(mob);
    if (mob != nullptr) savedTarget = SavedTarget();
}

bool Monster::doHurtTarget(Entity* target) {
    swing();
    level->broadcastSwing(*this);
    return target->hurt(DamageSource(DamageCause::EntityAttack, this), getAttackDamage(target));
}

int Monster::getAttackDamage(Entity* target) {
    return getDamageWith(getCarriedItem());
}

int Monster::getDamageWith(ItemInstance* item) {
    const int bonus = item != nullptr ? item->getAttackDamage(this) : 0;
    return bonus > 1 ? attackDamage + bonus : attackDamage;
}

float Monster::getWalkTargetValue(int x, int y, int z) {
    return 0.5f - level->getBrightness(x, y, z);
}

int Monster::getCreatureBaseType() const {
    return MobTypes::BaseEnemy;
}

bool Monster::givesLoot() {
    return wasHurtByPlayer() && super::givesLoot();
}

void Monster::addAdditonalSaveData(CompoundTag& entityTag) {
    super::addAdditonalSaveData(entityTag);
    entityTag.putBoolean("SpawnedByNight", nightly);
    // One saved before is still awaited
    const SavedTarget target = getTarget() ? SavedTarget(*getTarget()) : savedTarget;
    target.save(entityTag);
}

void Monster::readAdditionalSaveData(const CompoundTag& tag) {
    super::readAdditionalSaveData(tag);
    nightly = tag.getBoolean("SpawnedByNight");
    savedTarget.load(tag);
}
