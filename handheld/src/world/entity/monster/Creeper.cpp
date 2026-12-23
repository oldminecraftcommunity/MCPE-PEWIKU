#include "Creeper.h"

#include "../ai/goal/FloatGoal.h"
#include "../ai/goal/GoalSelector.h"
#include "../ai/goal/LookAtPlayerGoal.h"
#include "../ai/goal/MeleeAttackGoal.h"
#include "../ai/goal/RandomLookAroundGoal.h"
#include "../ai/goal/RandomStrollGoal.h"
#include "../ai/goal/SwellGoal.h"
#include "../ai/goal/target/HurtByTargetGoal.h"
#include "../ai/goal/target/NearestAttackableTargetGoal.h"
#include "../player/Player.h"
#include "../../item/Item.h"
#include "../../level/Level.h"
#include "../../../util/Mth.h"

constexpr float ExplosionRadius = 2.4f;

Creeper::Creeper(Level* level) : super(level), swell(0), oldSwell(0) {
    entityRendererId = ER_CREEPER_RENDERER;
    textureName = "mob/creeper.png";
    attributes.movementSpeed.setBase(0.2f);
    walkAnimFactor = 1.8f;
    entityData.define(DATA_SWELL_DIR, (SynchedEntityData::TypeChar)-1);
    entityData.define(DATA_IGNITED, (SynchedEntityData::TypeChar)0);

    goalSelector->addGoal(1, new FloatGoal(this));
    goalSelector->addGoal(2, new SwellGoal(this));
    // 0.12 also runs from ocelots, which Pewiku does not have
    goalSelector->addGoal(4, new MeleeAttackGoal(this, 1.25f, false));
    goalSelector->addGoal(5, new RandomStrollGoal(this, 1.0f));
    goalSelector->addGoal(6, new LookAtPlayerGoal(this, 8, 0.02f));
    goalSelector->addGoal(6, new RandomLookAroundGoal(this));

    targetSelector->addGoal(1, new NearestAttackableTargetGoal(this, 0, true));
    targetSelector->addGoal(2, new HurtByTargetGoal(this, false));
}

int Creeper::getMaxHealth() {
    return 20;
}

int Creeper::getEntityTypeId() const {
    return MobTypes::Creeper;
}

void Creeper::tick() {
    updateSwell();
    super::tick();
}

void Creeper::updateSwell() {
    oldSwell = swell;
    const int dir = getSwellDir();
    if (dir > 0 && swell == 0) level->playSound(this, "random.fuse", 1, 0.5f);
    swell = Mth::clamp(swell + dir, 0, MAX_SWELL);

    if (swell == MAX_SWELL && !level->isClientSide) {
        level->explode(this, x, y, z, ExplosionRadius);
        remove();
    }
}

float Creeper::getSwelling(float a) {
    return (oldSwell + (swell - oldSwell) * a) / (MAX_SWELL - 2);
}

bool Creeper::isSwelling() {
    return getSwellDir() > 0;
}

int Creeper::getSwellDir() {
    if (!isAlive()) return -1;
    return isIgnited() ? 1 : (int)entityData.getByte(DATA_SWELL_DIR);
}

void Creeper::setSwellDir(int dir) {
    entityData.set(DATA_SWELL_DIR, (SynchedEntityData::TypeChar)dir);
}

bool Creeper::interact(Player* player) {
    ItemInstance* item = player->inventory->getSelected();
    if (item == nullptr || item->id != Item::flintAndSteel->id) return super::interact(player);

    level->playSound(this, "fire.ignite", 1, random.nextFloat() * 0.4f + 0.8f);
    if (!level->isClientSide) entityData.set(DATA_IGNITED, (SynchedEntityData::TypeChar)1);
    item->hurtAndBreak(1, player);
    return true;
}

bool Creeper::isIgnited() {
    return entityData.getByte(DATA_IGNITED) != 0;
}

int Creeper::getDeathLoot() {
    return Item::sulphur->id;
}

std::string Creeper::getHurtSound() {
    return "mob.creeper";
}

std::string Creeper::getDeathSound() {
    return "mob.creeperdeath";
}
