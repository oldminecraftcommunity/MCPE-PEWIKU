#include "Spider.h"

#include "SpiderGoals.h"
#include "../ai/WallClimberPathNavigation.h"
#include "../ai/goal/FloatGoal.h"
#include "../ai/goal/GoalSelector.h"
#include "../ai/goal/LeapAtTargetGoal.h"
#include "../ai/goal/LookAtPlayerGoal.h"
#include "../ai/goal/RandomLookAroundGoal.h"
#include "../ai/goal/RandomStrollGoal.h"
#include "../ai/goal/target/HurtByTargetGoal.h"
#include "../MobFactory.h"
#include "../../item/Item.h"
#include "../../level/Level.h"

Spider::Spider(Level* level) : super(level) {
    entityRendererId = ER_SPIDER_RENDERER;
    textureName = "mob/spider.png";
    setSize(1.4f, 0.9f);
    attributes.movementSpeed.setBase(0.3f);
    entityData.define(DATA_FLAGS_ID, (DataFlagIdType)0);

    navigation.reset(new WallClimberPathNavigation(this, level));

    goalSelector->addGoal(1, new FloatGoal(this));
    goalSelector->addGoal(3, new SpiderAttackGoal(this));
    goalSelector->addGoal(4, new LeapAtTargetGoal(this, 0.4f, true));
    goalSelector->addGoal(5, new RandomStrollGoal(this, 0.8f));
    goalSelector->addGoal(6, new LookAtPlayerGoal(this, 8, 0.02f));
    goalSelector->addGoal(6, new RandomLookAroundGoal(this));

    targetSelector->addGoal(1, new HurtByTargetGoal(this, false));
    targetSelector->addGoal(2, new SpiderTargetGoal(this));
}

void Spider::tick() {
    super::tick();
    // The host decides, so that guests see the same climbing
    if (!level->isClientSide) setClimbing(horizontalCollision && navigation->hasDestination());
}

int Spider::getMaxHealth() {
    return 16;
}

int Spider::getEntityTypeId() const {
    return MobTypes::Spider;
}

bool Spider::onLadder() {
    return isClimbing();
}

void Spider::makeStuckInWeb() {}

float Spider::getModelScale() {
    return 1.0f;
}

bool Spider::isClimbing() {
    return entityData.getFlag<DataFlagIdType>(DATA_FLAGS_ID, 0);
}

void Spider::setClimbing(bool value) {
    if (value)
        entityData.setFlag<DataFlagIdType>(DATA_FLAGS_ID, 0);
    else
        entityData.clearFlag<DataFlagIdType>(DATA_FLAGS_ID, 0);
}

void Spider::playStepSound(int xt, int yt, int zt, int t) {
    super::playStepSound(xt, yt, zt, t);
    level->playSound(this, "mob.spider.walk", 1, 1);
}

void Spider::finalizeMobSpawn() {
    super::finalizeMobSpawn();
    if (level->isDay() && level->canSeeSky(Mth::floor(x), Mth::floor(y), Mth::floor(z))) return;
    if (random.nextInt(100) != 0) return;

    if (Mob* skeleton = MobFactory::SpawnMob(MobTypes::Skeleton, level, x, y, z, yRot)) {
        ((Monster*)skeleton)->setNightly();
        skeleton->startRiding(*this);
    }
}

const char* Spider::getAmbientSound() {
    return "mob.spider";
}

std::string Spider::getHurtSound() {
    return "mob.spider";
}

std::string Spider::getDeathSound() {
    return "mob.spiderdeath";
}

int Spider::getDeathLoot() {
    return Item::string->id;
}
