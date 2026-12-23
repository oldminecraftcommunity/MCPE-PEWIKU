#include "Pig.h"

#include "../ai/PathNavigation.h"
#include "../../item/Item.h"
#include "../../item/ItemInstance.h"

Pig::Pig(Level* level) : super(level) {
    entityRendererId = ER_PIG_RENDERER;

    textureName = "mob/pig.png";
    setAdultSize(0.9f, 0.9f);
    attributes.movementSpeed.setBase(0.25f);
    walkAnimFactor = 1.8f;

    navigation->setAvoidWater(true);
    addAnimalGoals(1.25f, 1.2f, 1.0f);
    //entityData.define(DATA_SADDLE_ID, (SynchedEntityData::TypeChar) 0);
}

int Pig::getEntityTypeId() const {
    return MobTypes::Pig;
}

bool Pig::hasSaddle() {
    return false;
    //return (entityData.getByte(DATA_SADDLE_ID) & 1) != 0;
}

void Pig::setSaddle(bool value) {
    //if (value) {
    //    entityData.set(DATA_SADDLE_ID, (char) 1);
    //} else {
    //    entityData.set(DATA_SADDLE_ID, (char) 0);
    //}
}

const char* Pig::getAmbientSound() {
    return "mob.pig";
}

std::string Pig::getHurtSound() {
    return "mob.pig";
}

std::string Pig::getDeathSound() {
    return "mob.pigdeath";
}

int Pig::getDeathLoot() {
    if (isOnFire()) return Item::porkChop_cooked->id;
    return Item::porkChop_raw->id;
}

int Pig::getMaxHealth() {
    return 10;
}

bool Pig::isFood(const ItemInstance* item) {
    return item->id == Item::carrot->id || item->id == Item::potato->id || item->id == Item::beetroot->id;
}
