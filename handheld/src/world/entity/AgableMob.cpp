#include "AgableMob.h"

#include "../level/Level.h"
#include "../../nbt/Tag.h"

// 0.12.3 counts the age twice a tick: a baby grows up in 10 minutes
constexpr int AgingPerTick = 2;

AgableMob::AgableMob(Level* level) : super(level), age(0) {
    entityData.define(DATA_FLAGS_ID, (SynchedEntityData::TypeChar)0);
}

int AgableMob::getAge() {
    if (!level->isClientSide) return age;
    if (getAgableFlag(DATAFLAG_ISBABY)) return -1;
    return getAgableFlag(DATAFLAG_RESTING) ? 1 : 0;
}

void AgableMob::setAge(int age) {
    this->age = age;
    setAgableFlag(DATAFLAG_ISBABY, age < 0);
    setAgableFlag(DATAFLAG_RESTING, age > 0);
    updateBabySize();
}

bool AgableMob::isBaby() {
    return getAge() < 0;
}

void AgableMob::aiStep() {
    super::aiStep();

    if (level->isClientSide || age == 0) return;
    const int step = Mth::Min(AgingPerTick, Mth::abs(age));
    setAge(age < 0 ? age + step : age - step);
}

bool AgableMob::getAgableFlag(int flag) {
    return entityData.getFlag<SynchedEntityData::TypeChar>(DATA_FLAGS_ID, flag);
}

void AgableMob::setAgableFlag(int flag, bool value) {
    if (value)
        entityData.setFlag<SynchedEntityData::TypeChar>(DATA_FLAGS_ID, flag);
    else
        entityData.clearFlag<SynchedEntityData::TypeChar>(DATA_FLAGS_ID, flag);
}

void AgableMob::addAdditonalSaveData(CompoundTag& tag) {
    super::addAdditonalSaveData(tag);
    tag.putInt("Age", age);
}

void AgableMob::readAdditionalSaveData(const CompoundTag& tag) {
    super::readAdditionalSaveData(tag);
    setAge(tag.getInt("Age"));
}
