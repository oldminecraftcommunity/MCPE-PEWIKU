#include "HumanoidMonster.h"

#include "../item/ItemEntity.h"
#include "../projectile/Arrow.h"
#include "../../Difficulty.h"
#include "../../item/ArmorItem.h"
#include "../../level/Level.h"
#include "../../../nbt/Tag.h"
#include "../../../util/Mth.h"

// As in 0.12: the chance at a special multiplier of 1, and three chances to go up a tier
constexpr float ArmorChance = 0.15f;
constexpr float TierUpChance = 0.095f;
constexpr int TierUpRolls = 3;
// The chance to stop before each piece but the boots
constexpr float StopChance = 0.25f;
constexpr float HardStopChance = 0.1f;

// Of the gear it spawned with; weapons that drop are always worn
constexpr float WeaponDropChance = 0.1f;
constexpr float ArmorDropChance = 0.8f;
constexpr float IntactArmorShare = 0.5f;

constexpr float ArrowSpeed = 1.6f;
// Of a skeleton, as in 0.11; 0.12 spreads its arrows eight times less
constexpr float BornArcherSpread = 32;
constexpr float ArrowSpread = 8;
constexpr int ArrowDamage = 4;

HumanoidMonster::HumanoidMonster(Level* level) : super(level), armorIsLoot() {
    entityData.define(DATA_CARRIED_ITEM_ID, ItemInstance());
    for (int i = 0; i < NUM_ARMOR; i++)
        entityData.define(DATA_ARMOR_ID + i, ItemInstance());
}

void HumanoidMonster::tick() {
    super::tick();
    if (level->isClientSide)
        readGearData();
    else
        writeGearData();
}

void HumanoidMonster::aiStep() {
    super::aiStep();
    if (!level->isClientSide && isAlive() && level->getRule(WorldRule::MobPickup)) pickUpLoot();
}

void HumanoidMonster::die(Entity* source) {
    super::die(source);
    // What it took from the ground falls in any case
    if (!level->isClientSide) dropGear(level->getRule(WorldRule::MobLoot));
}

void HumanoidMonster::leavePeacefulLevel() {
    dropGear(false);
    super::leavePeacefulLevel();
}

// Starting gear

void HumanoidMonster::finalizeMobSpawn() {
    super::finalizeMobSpawn();
    determineStartingGear();
}

void HumanoidMonster::determineStartingGear() {
    rollArmor();
}

// From the helmet down, and each piece but the boots may end the set
void HumanoidMonster::rollArmor() {
    if (random.nextFloat() >= ArmorChance * level->getSpecialMultiplier() * getGearLuck()) return;

    int tier = random.nextInt(2);
    for (int i = 0; i < TierUpRolls; i++)
        if (random.nextFloat() < TierUpChance) tier++;

    const float stopChance = Difficulty::getDanger(level->difficulty) == Difficulty::HARD ? HardStopChance : StopChance;
    for (int slot = ArmorItem::SLOT_HEAD; slot <= ArmorItem::SLOT_FEET; slot++) {
        if (slot != ArmorItem::SLOT_FEET && random.nextFloat() < stopChance) return;
        Item* item = ArmorItem::getArmorForSlot(slot, tier);
        if (item == nullptr) continue;
        const ItemInstance piece(item, 1);
        setArmor(slot, &piece);
    }
}

void HumanoidMonster::setStartingWeapon(const ItemInstance& weapon) {
    pack.replaceHeld(weapon, false);
    writeGearData();
}

int HumanoidMonster::getGearLuck() const {
    return level->difficulty == Difficulty::NIGHTMARE ? 2 : 1;
}

// Loot

void HumanoidMonster::pickUpLoot() {
    AABB reach = bb.grow(1, 0, 1);
    // A rider reaches what lies at the feet of its mount
    if (isRiding()) reach.y0 = Mth::Min(reach.y0, getRiding()->bb.y0);

    bool hasTaken = false;
    const EntityList nearby = level->getEntities(this, reach);
    for (Entity* entity : nearby) {
        if (!entity->isItemEntity() || entity->removed) continue;
        ItemEntity* itemEntity = (ItemEntity*)entity;
        if (itemEntity->throwTime > 0 || !take(itemEntity->item)) continue;

        const float pitch = ((random.nextFloat() - random.nextFloat()) * 0.7f + 1) * 2;
        level->playSound(itemEntity, "random.pop", 0.2f, pitch);
        itemEntity->remove();
        hasTaken = true;
    }
    if (!hasTaken) return;
    chooseHeldItem();
    setPersistent();
}

bool HumanoidMonster::take(ItemInstance& item) {
    if (wearIfBetter(item) || pack.add(item, true)) return true;

    const ItemInstance* bow = pack.find(Item::bow->id);
    if (bow == nullptr && item.id == Item::bow->id) bow = &item;
    int worst = 0;
    for (int i = 1; i < MobPack::Size; i++)
        if (getUsefulness(pack[i].item, bow) < getUsefulness(pack[worst].item, bow)) worst = i;
    if (getUsefulness(item, bow) <= getUsefulness(pack[worst].item, bow)) return false;

    spawnAtLocation(new ItemInstance(pack[worst].item), 0);
    pack[worst].item = item;
    pack[worst].isLoot = true;
    return true;
}

int HumanoidMonster::getUsefulness(ItemInstance& item, const ItemInstance* bow) {
    const bool isForShooting = &item == bow || (item.id == Item::arrow->id && bow != nullptr && !isBornArcher());
    const int damage = isForShooting ? getShotValue() : getDamageWith(&item);
    return Mth::Max(damage - getDamageWith(nullptr), 0);
}

bool HumanoidMonster::wearIfBetter(const ItemInstance& item) {
    if (!ItemInstance::isArmorItem(&item)) return false;
    const ArmorItem* armorItem = (ArmorItem*)item.getItem();
    const int slot = armorItem->slot;
    const ItemInstance* worn = getArmor(slot);
    if (worn != nullptr) {
        if (armorItem->armorType.tier <= ((ArmorItem*)worn->getItem())->armorType.tier) return false;
        if (!pack.add(*worn, armorIsLoot[slot])) spawnAtLocation(new ItemInstance(*worn), 0);
    }
    setArmor(slot, &item);
    armorIsLoot[slot] = true;
    return true;
}

void HumanoidMonster::dropGear(bool withStartingGear) {
    for (int i = 0; i < NUM_ARMOR; i++) {
        if (armorIsLoot[i])
            dropItem(armor[i], false);
        else if (withStartingGear && random.nextFloat() < ArmorDropChance)
            dropItem(armor[i], random.nextFloat() >= IntactArmorShare);
        armor[i].setNull();
    }
    for (int i = 0; i < MobPack::Size; i++) {
        if (pack[i].isLoot)
            dropItem(pack[i].item, false);
        else if (withStartingGear && random.nextFloat() < WeaponDropChance)
            dropItem(pack[i].item, true);
        pack[i].item.setNull();
    }
}

void HumanoidMonster::dropItem(const ItemInstance& item, bool wear) {
    if (item.isNull()) return;
    ItemInstance* dropped = new ItemInstance(item);
    if (wear && dropped->isDamageableItem())
        dropped->hurt(random.nextInt(dropped->getMaxDamage() - dropped->getDamageValue() + 1));
    drop(dropped, true);
}

// Weapons

ItemInstance* HumanoidMonster::getCarriedItem() {
    return pack.getHeld();
}

int HumanoidMonster::getWeaponValue(ItemInstance& item) {
    return item.id == Item::bow->id ? getBowValue() : getDamageWith(&item);
}

int HumanoidMonster::getBowValue() {
    return isBornArcher() || pack.find(Item::arrow->id) != nullptr ? getShotValue() : 0;
}

int HumanoidMonster::getShotValue() const {
    return isBornArcher() ? ArrowDamage * 2 - 1 : ArrowDamage;
}

void HumanoidMonster::chooseHeldItem() {
    ItemInstance* held = pack.getHeld();
    int bestSlot = MobPack::NoSlot;
    int bestValue = getDamageWith(nullptr);
    for (int i = 0; i < MobPack::Size; i++) {
        if (pack[i].item.isNull()) continue;
        const int value = getWeaponValue(pack[i].item);
        const bool isAsGoodInHand = bestSlot != MobPack::NoSlot && value == bestValue && &pack[i].item == held;
        if (value <= bestValue && !isAsGoodInHand) continue;
        bestSlot = i;
        bestValue = value;
    }
    pack.hold(bestSlot != MobPack::NoSlot ? bestSlot : pack.getRandomSlot(random));
}

bool HumanoidMonster::doHurtTarget(Entity* target) {
    if (!super::doHurtTarget(target)) return false;
    ItemInstance* weapon = pack.getHeld();
    if (weapon != nullptr && target->isMob()) {
        weapon->hurtEnemy((Mob*)target, this);
        if (weapon->count == 0) {
            weapon->setNull();
            chooseHeldItem();
        }
    }
    return true;
}

bool HumanoidMonster::fightsWithBow() {
    const ItemInstance* weapon = pack.getHeld();
    return weapon != nullptr && weapon->id == Item::bow->id && getBowValue() > getDamageWith(nullptr);
}

// Aims as the skeleton of 0.11 does
void HumanoidMonster::shootAt(Mob* target) {
    Arrow* arrow = new Arrow(level, this, 1);
    const float xd = target->x - x;
    const float zd = target->z - z;
    const float yd = target->y + target->getHeadHeight() - 0.7f - arrow->y;
    const float lift = Mth::sqrt(xd * xd + zd * zd) * 0.2f;
    float spread = ArrowSpread;
    if (isBornArcher()) {
        if (level->difficulty >= Difficulty::NIGHTMARE)      spread = 2;
        else if (level->difficulty == Difficulty::HARD)       spread = 4;
        else if (level->difficulty == Difficulty::NORMAL)     spread = 8;
        else if (level->difficulty == Difficulty::EASY)       spread = 16;
        else                                                  spread = BornArcherSpread;
    }
    arrow->shoot(xd, yd + lift, zd, ArrowSpeed, spread);
    // Out of the pack, so a player can pick it up
    arrow->playerArrow = !isBornArcher();

    level->playSound(this, "random.bow", 1.0f, 1 / (level->random.nextFloat() * 0.4f + 0.8f));
    // Guests get the motion that the arrow has now
    level->addEntity(arrow);

    ItemInstance* bow = pack.getHeld();
    bow->hurtAndBreak(1, this);
    if (bow->count == 0) bow->setNull();
    if (!isBornArcher()) {
        ItemInstance* arrows = pack.find(Item::arrow->id);
        if (--arrows->count == 0) arrows->setNull();
    }
    if (!fightsWithBow()) chooseHeldItem();
}

// What guests see

void HumanoidMonster::writeGearData() {
    entityData.set(DATA_CARRIED_ITEM_ID, ItemInstance::cloneSafe(pack.getHeld()));
    for (int i = 0; i < NUM_ARMOR; i++)
        entityData.set(DATA_ARMOR_ID + i, armor[i]);
}

void HumanoidMonster::readGearData() {
    pack.replaceHeld(entityData.getItemInstance(DATA_CARRIED_ITEM_ID), false);
    for (int i = 0; i < NUM_ARMOR; i++)
        armor[i] = entityData.getItemInstance(DATA_ARMOR_ID + i);
}

void HumanoidMonster::addAdditonalSaveData(CompoundTag& entityTag) {
    super::addAdditonalSaveData(entityTag);
    pack.save(entityTag);
    int lootSlots = 0;
    for (int i = 0; i < NUM_ARMOR; i++)
        if (armorIsLoot[i]) lootSlots |= 1 << i;
    entityTag.putByte("LootArmor", (char)lootSlots);
}

void HumanoidMonster::readAdditionalSaveData(const CompoundTag& tag) {
    super::readAdditionalSaveData(tag);
    pack.load(tag);
    const int lootSlots = tag.getByte("LootArmor");
    for (int i = 0; i < NUM_ARMOR; i++)
        armorIsLoot[i] = (lootSlots & (1 << i)) != 0;
    writeGearData();
}
