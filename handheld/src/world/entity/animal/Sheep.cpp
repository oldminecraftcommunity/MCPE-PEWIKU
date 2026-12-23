#include "Sheep.h"
#include "../ai/PathNavigation.h"
#include "../ai/goal/EatTileGoal.h"
#include "../ai/goal/GoalSelector.h"
#include "../../item/DyePowderItem.h"

const float Sheep::COLOR[][3] = {
    {1.0f, 1.0f, 1.0f},  // white
    {0.95f, 0.7f, 0.2f}, // orange
    {0.9f, 0.5f, 0.85f}, // magenta
    {0.6f, 0.7f, 0.95f}, // light blue
    {0.9f, 0.9f, 0.2f},  // yellow
    {0.5f, 0.8f, 0.1f},  // light green
    {0.95f, 0.7f, 0.8f}, // pink
    {0.3f, 0.3f, 0.3f},  // gray
    {0.6f, 0.6f, 0.6f},  // silver
    {0.3f, 0.6f, 0.7f},  // cyan
    {0.7f, 0.4f, 0.9f},  // purple
    {0.2f, 0.4f, 0.8f},  // blue
    {0.5f, 0.4f, 0.3f},  // brown
    {0.4f, 0.5f, 0.2f},  // green
    {0.8f, 0.3f, 0.3f},  // red
    {0.1f, 0.1f, 0.1f},  // black
};
const int Sheep::NumColors = sizeof(Sheep::COLOR) / sizeof(Sheep::COLOR[0]);

Sheep::Sheep(Level* level) : super(level), eatAnimationTick(0), eatTileGoal(new EatTileGoal(this)) {
    entityRendererId = ER_SHEEP_RENDERER;

    this->textureName = "mob/sheep.png";
    setAdultSize(0.9f, 1.3f);
    attributes.movementSpeed.setBase(0.23f);
    walkAnimFactor = 1.2f;

    // sheared and color share a char
    entityData.define(DATA_WOOL_ID, (SynchedEntityData::TypeChar)0);

    navigation->setAvoidWater(true);
    addAnimalGoals(1.25f, 1.2f, 1.0f);
    goalSelector->addGoal(GrazeGoalPriority, eatTileGoal);
}

int Sheep::getMaxHealth() {
    return 8;
}

// The host takes the animation from the goal, a guest counts it down after the event
void Sheep::aiStep() {
    if (level->isClientSide) eatAnimationTick = Mth::Max(0, eatAnimationTick - 1);
    super::aiStep();
}

void Sheep::newServerAiStep() {
    eatAnimationTick = eatTileGoal->getEatAnimationTick();
    super::newServerAiStep();
}

void Sheep::handleEntityEvent(char id) {
    if (id == EntityEvent::EAT_GRASS) {
        eatAnimationTick = EAT_ANIMATION_TICKS;
    } else {
        super::handleEntityEvent(id);
    }
}

float Sheep::getHeadEatPositionScale(float a) {
    if (eatAnimationTick <= 0) {
        return 0;
    }
    if (eatAnimationTick >= 4 && eatAnimationTick <= (EAT_ANIMATION_TICKS - 4)) {
        return 1;
    }
    if (eatAnimationTick < 4) {
        return ((float)eatAnimationTick - a) / 4.f;
    }
    return -((float)(eatAnimationTick - EAT_ANIMATION_TICKS) - a) / 4.f;
}

float Sheep::getHeadEatAngleScale(float a) {
    if (eatAnimationTick > 4 && eatAnimationTick <= (EAT_ANIMATION_TICKS - 4)) {
        float scale = ((float)(eatAnimationTick - 4) - a) / (float)(EAT_ANIMATION_TICKS - 8);
        return Mth::PI * .20f + Mth::PI * .07f * Mth::sin(scale * 28.7f);
    }
    if (eatAnimationTick > 0) {
        return Mth::PI * .20f;
    }
    return ((xRot / (float)(180 / Mth::PI)));
}

bool Sheep::interact(Player* player) {
    if (super::interact(player)) return true;

    ItemInstance* item = player->inventory->getSelected();
    if (item == nullptr || item->id != ((Item*)Item::shears)->id || isSheared() || isBaby()) return false;
    level->playSound(this, "mob.sheep.shear", 1, 1);
    if (!level->isClientSide) shear();
    item->hurtAndBreak(1, player);
    return true;
}

void Sheep::shear() {
    setSheared(true);
    int count = 1 + random.nextInt(3);
    for (int i = 0; i < count; i++) {
        ItemEntity* ie = spawnAtLocation(new ItemInstance(Tile::cloth->id, 1, getColor()), 1);
        ie->yd += random.nextFloat() * 0.05f;
        ie->xd += (random.nextFloat() - random.nextFloat()) * 0.1f;
        ie->zd += (random.nextFloat() - random.nextFloat()) * 0.1f;
    }
}

void Sheep::finalizeMobSpawn() {
    setColor(getSheepColor(&level->random));
}

// A lamb has the color of one of its parents
Animal* Sheep::getBreedOffspring(Animal* partner) {
    Sheep* lamb = (Sheep*)super::getBreedOffspring(partner);
    lamb->setColor(level->random.nextBoolean() ? getColor() : ((Sheep*)partner)->getColor());
    return lamb;
}

void Sheep::ate() {
    setSheared(false);
    if (isBaby()) setAge(Mth::Min(getAge() + SharedConstants::TicksPerSecond * 60, 0));
}

void Sheep::addAdditonalSaveData(CompoundTag& tag) {
    super::addAdditonalSaveData(tag);
    tag.putBoolean("Sheared", isSheared());
    tag.putByte("Color", (char)getColor());
}

void Sheep::readAdditionalSaveData(const CompoundTag& tag) {
    super::readAdditionalSaveData(tag);
    setSheared(tag.getBoolean("Sheared"));
    setColor((int)tag.getByte("Color"));
}

int Sheep::getColor() const {
    return (int)(entityData.getByte(DATA_WOOL_ID) & 0x0f);
}

void Sheep::setColor(int color) {
    char current = entityData.getByte(DATA_WOOL_ID);
    entityData.set(DATA_WOOL_ID, (SynchedEntityData::TypeChar)((current & 0xf0) | (color & 0x0f)));
}

bool Sheep::isSheared() const {
    return (entityData.getByte(DATA_WOOL_ID) & 0x10) != 0;
}

void Sheep::setSheared(bool value) {
    char current = entityData.getByte(DATA_WOOL_ID);
    if (value) {
        entityData.set(DATA_WOOL_ID, (SynchedEntityData::TypeChar)(current | 0x10));
    } else {
        entityData.set(DATA_WOOL_ID, (SynchedEntityData::TypeChar)(current & ~0x10));
    }
}

int Sheep::getSheepColor(Random* random) {
    int nextInt = random->nextInt(100);
    if (nextInt < 5) return 15 - DyePowderItem::BLACK;
    if (nextInt < 10) return 15 - DyePowderItem::GRAY;
    if (nextInt < 15) return 15 - DyePowderItem::SILVER;
    if (nextInt < 18) return 15 - DyePowderItem::BROWN;

    if (random->nextInt(500) == 0) return 15 - DyePowderItem::PINK;

    return 0; // white
}

int Sheep::getEntityTypeId() const {
    return MobTypes::Sheep;
}

void Sheep::dropDeathLoot(/* bool wasKilledByPlayer, int playerBonusLevel*/) {
    if (!isSheared()) {
        // killing a non-sheared sheep will drop a single block of cloth
        spawnAtLocation(new ItemInstance(Tile::cloth->id, 1, getColor()), 0);
    }
}

int Sheep::getDeathLoot() {
    return Tile::cloth->id;
}

void Sheep::jumpFromGround() {
    if (eatAnimationTick <= 0) {
        super::jumpFromGround();
    }
}

const char* Sheep::getAmbientSound() {
    return "mob.sheep";
}

std::string Sheep::getHurtSound() {
    return "mob.sheep";
}

std::string Sheep::getDeathSound() {
    return "mob.sheep";
}
