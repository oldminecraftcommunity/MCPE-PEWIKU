#include "Zombie.h"

#include "../ai/PathNavigation.h"
#include "../animal/Chicken.h"
#include "../MobFactory.h"
#include "../ai/goal/BreakDoorGoal.h"
#include "../ai/goal/FloatGoal.h"
#include "../ai/goal/GoalSelector.h"
#include "../ai/goal/LookAtPlayerGoal.h"
#include "../ai/goal/MoveTowardsRestrictionGoal.h"
#include "../ai/goal/RandomLookAroundGoal.h"
#include "../ai/goal/RandomStrollGoal.h"
#include "../ai/goal/WeaponAttackGoal.h"
#include "../ai/goal/target/HurtByTargetGoal.h"
#include "../ai/goal/target/NearestAttackableTargetGoal.h"
#include "../../Difficulty.h"
#include "../../item/Item.h"
#include "../../level/Level.h"
#include "../../../nbt/Tag.h"
#include "../../../util/Mth.h"

constexpr float WeaponChance = 0.01f;
constexpr float HardWeaponChance = 0.05f;
constexpr float RareLootChance = 0.025f;
constexpr float BabyChance = 0.05f;
constexpr float BabySpeedBoost = 0.5f;
static const char* const BabyModifier = "Baby speed boost";
static const char* const SpawnModifier = "RandomSpawnBonus";
constexpr float ChickenJockeyChance = 0.08f;
// A baby rides a chicken this close, or one that comes with it
constexpr float ChickenRange = 10;

Zombie::Zombie(Level* level) : Zombie(level, true) {}

Zombie::Zombie(Level* level, bool addTargetGoals) : super(level) {
    entityRendererId = ER_ZOMBIE_RENDERER;
    textureName = "mob/zombie.png";
    setAdultSize(0.6f, 1.8f);
    attributes.movementSpeed.setBase(0.23f);
    walkAnimFactor = 1.6f;
    attributes.followRange.setBase(35);
    attackDamage = 3;
    entityData.define(DATA_BABY_ID, (SynchedEntityData::TypeChar)0);

    navigation->setCanOpenDoors(true);
    addGoals();
    if (addTargetGoals) this->addTargetGoals();
}

void Zombie::addGoals() {
    goalSelector->addGoal(0, new FloatGoal(this));
    goalSelector->addGoal(1, new BreakDoorGoal(this));
    goalSelector->addGoal(2, new WeaponAttackGoal(this, 1.0f, false));
    goalSelector->addGoal(4, new MoveTowardsRestrictionGoal(this, 1.0f));
    goalSelector->addGoal(6, new RandomStrollGoal(this, 1.0f));
    goalSelector->addGoal(7, new LookAtPlayerGoal(this, 8, 0.02f));
    goalSelector->addGoal(7, new RandomLookAroundGoal(this));
    // 0.12 also hunts villagers, which Pewiku does not have
}

void Zombie::addTargetGoals() {
    targetSelector->addGoal(1, new HurtByTargetGoal(this, false));
    targetSelector->addGoal(2, new NearestAttackableTargetGoal(this, 0, true));
}

int Zombie::getMaxHealth() {
    return 20;
}

int Zombie::getEntityTypeId() const {
    return MobTypes::Zombie;
}

void Zombie::aiStep() {
    burnInDaylight();
    super::aiStep();
}

bool Zombie::givesLoot() {
    return wasHurtByPlayer();
}

void Zombie::dropDeathLoot() {
    // Feathers stand in for rotten flesh, which Pewiku does not have
    if (random.nextInt(4) == 0) spawnAtLocation(Item::feather->id, 1);
    if (random.nextFloat() >= RareLootChance) return;
    const Item* rareLoot[] = {Item::ironIngot, Item::carrot, Item::potato};
    spawnAtLocation(rareLoot[random.nextInt(3)]->id, 1);
}

bool Zombie::isBaby() {
    return entityData.getByte(DATA_BABY_ID) == 1;
}

void Zombie::setBaby(bool baby) {
    if (baby == isBaby()) return;
    entityData.set(DATA_BABY_ID, (SynchedEntityData::TypeChar)(baby ? 1 : 0));
    if (baby)
        attributes.movementSpeed.setModifier(BabyModifier, BabySpeedBoost, Attribute::MultiplyBase);
    else
        attributes.movementSpeed.removeModifier(BabyModifier);
    updateBabySize();
}

void Zombie::finalizeMobSpawn() {
    super::finalizeMobSpawn();
    if (random.nextFloat() < BabyChance) {
        setBaby(true);
        if (random.nextFloat() < ChickenJockeyChance) rideChicken();
    }

    attributes.knockbackResistance.setModifier(SpawnModifier, random.nextFloat() * 0.05f, Attribute::Add);
    const float followBonus = random.nextFloat() * 1.5f;
    if (followBonus > 1) attributes.followRange.setModifier(SpawnModifier, followBonus, Attribute::MultiplyTotal);
}

void Zombie::rideChicken() {
    EntityList chickens;
    level->getEntitiesOfType(MobTypes::Chicken, bb.grow(ChickenRange, ChickenRange, ChickenRange), chickens);
    Chicken* chicken = nullptr;
    float nearestDistSqr = ChickenRange * ChickenRange;
    for (unsigned int i = 0; i < chickens.size(); ++i) {
        const float distSqr = distanceToSqr(chickens[i]);
        if (chickens[i]->getRider() || distSqr >= nearestDistSqr) continue;
        chicken = (Chicken*)chickens[i];
        nearestDistSqr = distSqr;
    }

    if (chicken == nullptr) chicken = (Chicken*)MobFactory::SpawnMob(MobTypes::Chicken, level, x, y, z, yRot);
    if (chicken == nullptr) return;
    chicken->setChickenJockey(true);
    startRiding(*chicken);
}

void Zombie::determineStartingGear() {
    super::determineStartingGear();
    const float chance = Difficulty::getDanger(level->difficulty) == Difficulty::HARD ? HardWeaponChance : WeaponChance;
    if (random.nextFloat() >= chance * getGearLuck()) return;
    setStartingWeapon(ItemInstance(random.nextInt(3) == 0 ? Item::sword_iron : Item::shovel_iron, 1));
}

int Zombie::getArmorValue() {
    return Mth::Min(super::getArmorValue() + 2, 20);
}

void Zombie::addAdditonalSaveData(CompoundTag& entityTag) {
    super::addAdditonalSaveData(entityTag);
    entityTag.putBoolean("IsBaby", isBaby());
}

void Zombie::readAdditionalSaveData(const CompoundTag& tag) {
    super::readAdditionalSaveData(tag);
    setBaby(tag.getBoolean("IsBaby"));
}

const char* Zombie::getAmbientSound() {
    return "mob.zombie";
}

std::string Zombie::getHurtSound() {
    return "mob.zombiehurt";
}

std::string Zombie::getDeathSound() {
    return "mob.zombiedeath";
}
