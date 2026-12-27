#include "Player.h"
#include "Inventory.h"
#include "PlayerTags.h"
#include "../item/ItemEntity.h"
#include "../../level/Level.h"
#include "../../item/ItemInstance.h"
#include "../../item/BowItem.h"
#include "../../inventory/BaseContainerMenu.h"
#include "../../../nbt/Tag.h"

#include "../../../network/RakNetInstance.h"
#include "../../../network/packet/AnimatePacket.h"
#include "../../inventory/FurnaceMenu.h"
#include "../SharedFlags.h"
#include "../../level/tile/BedTile.h"
#include "../../Direction.h"
#include "../EntityEvent.h"
#include "../../Difficulty.h"
#include "../../item/ArmorItem.h"

Player::Player(Level* level, bool isCreative)
    : super(level), inventoryMenu(*this), armorMenu(*this), respawnPosition(0, -1, 0) {
    canRemove = false;

    _init();
    entityRendererId = ER_PLAYER_RENDERER;

    autoSendPosRot = false;
    inventory = new Inventory(this, isCreative);

    heightOffset = 1.62f;

    Pos spawnPos = level->getSharedSpawnPos();
    this->moveTo((float)spawnPos.x + 0.5f, (float)(spawnPos.y + 1), (float)spawnPos.z + 0.5f, 0, 0);

    health = MAX_HEALTH;
    modelName = "humanoid";
    rotOffs = 180;
    flameTime = 20;

    textureName = "mob/char.png";
    entityData.define(DATA_PLAYER_FLAGS_ID, (PlayerFlagIDType)0);
    entityData.define(DATA_BED_POSITION_ID, Pos());
    //entityData.define(DATA_PLAYER_RUNNING_ID, (SynchedEntityData::TypeChar) 0);
}

Player::~Player() {
    delete inventory;
}
bool Player::isSleeping() {
    return playerIsSleeping;
}
int Player::startSleepInBed(int x, int y, int z) {
    if (!level->isClientSide) {
        if (isSleeping() || !isAlive()) {
            return BedSleepingResult::OTHER_PROBLEM;
        }
        if (Mth::abs(this->x - x) > 3 || Mth::abs(this->y - y) > 4 || Mth::abs(this->z - z) > 3) {
            return BedSleepingResult::TOO_FAR_AWAY;
        }
        if (level->dimension->isNaturalDimension()) {
            return BedSleepingResult::NOT_POSSIBLE_HERE;
        }
        if (level->isDay()) {
            return BedSleepingResult::NOT_POSSIBLE_NOW;
        }
        float hRange = 8;
        float vRange = 5;
        EntityList monsters;
        level->getEntitiesOfClass(
            MobTypes::BaseEnemy, AABB(x - hRange, y - vRange, z - hRange, x + hRange, y + vRange, z + hRange), monsters
        );
        if (!monsters.empty()) {
            return BedSleepingResult::NOT_SAFE;
        }
    }

    setSize(0.2f, 0.2f);
    heightOffset = 0.2f;
    if (level->hasChunkAt(x, y, z)) {
        int data = level->getData(x, y, z);
        int direction = BedTile::getDirection(data);
        float xo = 0.5f, zo = 0.5f;
        switch (direction) {
        case Direction::SOUTH: zo = 0.9f; break;
        case Direction::NORTH: zo = 0.1f; break;
        case Direction::WEST: xo = 0.1f; break;
        case Direction::EAST: xo = 0.9f; break;
        }
        setBedOffset(direction);
        setPos(x + xo, y + 15.0f / 16.0f, z + zo);
    } else {
        setPos(x + 0.5f, y + 1.0f / 16.0f, z + 0.5f);
    }
    playerIsSleeping = true;
    sleepCounter = 0;
    bedPosition = Pos(x, y, z);
    xd = zd = yd = 0;
    if (!level->isClientSide) {
        level->updateSleepingPlayerList();
    }
    entityData.set<Pos>(DATA_BED_POSITION_ID, bedPosition);
    entityData.setFlag<SharedFlagsInformation::SharedFlagsInformationType>(DATA_PLAYER_FLAGS_ID, PLAYER_SLEEP_FLAG);
    return BedSleepingResult::OK;
}

void Player::stopSleepInBed(bool forcefulWakeUp, bool updateLevelList, bool saveRespawnPoint) {
    if (!isSleeping()) return;
    setSize(0.6f, 1.8f);
    setDefaultHeadHeight();
    Pos standUp = bedPosition;
    if (level->getTile(int(bedPosition.x), int(bedPosition.y), int(bedPosition.z)) == Tile::bed->id) {
        BedTile::setOccupied(level, int(bedPosition.x), int(bedPosition.y), int(bedPosition.z), false);
        bool foundStandUpPosition =
            BedTile::findStandUpPosition(level, int(bedPosition.x), int(bedPosition.y), int(bedPosition.z), 0, standUp);
        if (!foundStandUpPosition) {
            standUp = Pos(bedPosition.x, bedPosition.y, bedPosition.z);
        }
        setPos(standUp.x + 0.5f, standUp.y + heightOffset + 0.1f, standUp.z + 0.5f);
    }
    playerIsSleeping = false;
    if (!level->isClientSide && updateLevelList) {
        level->updateSleepingPlayerList();
    }
    if (forcefulWakeUp) {
        sleepCounter = 0;
    } else {
        sleepCounter = SLEEP_DURATION;
    }
    // Quick fix to make the spawn position always saved, not sure if we always want to save this position but I like it.
    if (true || saveRespawnPoint) {
        Pos newRespawnPos;
        BedTile::findStandUpPosition(level, bedPosition.x, bedPosition.y, bedPosition.z, 0, newRespawnPos);
        setRespawnPosition(newRespawnPos);
    }
    entityData.clearFlag<SharedFlagsInformation::SharedFlagsInformationType>(DATA_PLAYER_FLAGS_ID, PLAYER_SLEEP_FLAG);
    allPlayersSleeping = false;
}

int Player::getSleepTimer() {
    return allPlayersSleeping ? sleepCounter : 0;
}
void Player::setAllPlayersSleeping() {
    sleepCounter = 0;
    allPlayersSleeping = true;
}
void Player::setBedOffset(int bedDirection) {
    bedOffsetX = 0;
    bedOffsetZ = 0;
    switch (bedDirection) {
    case Direction::SOUTH: bedOffsetZ = -1.8f; break;
    case Direction::NORTH: bedOffsetZ = 1.8f; break;
    case Direction::WEST: bedOffsetX = 1.8f; break;
    case Direction::EAST: bedOffsetX = -1.8f; break;
    }
}
bool Player::isSleepingLongEnough() {
    return isSleeping() && sleepCounter >= SLEEP_DURATION;
}

float Player::getSleepRotation() {
    if (isSleeping()) {
        int data = level->getData(bedPosition.x, bedPosition.y, bedPosition.z);
        int direction = BedTile::getDirection(data);
        switch (direction) {
        case Direction::SOUTH: return 90;
        case Direction::WEST: return 0;
        case Direction::NORTH: return 270;
        case Direction::EAST: return 180;
        }
    }
    return 0;
}

bool Player::checkBed() {
    return (level->getTile(bedPosition.x, bedPosition.y, bedPosition.z) == Tile::bed->id);
}

void Player::tick() {
    bool shouldSleep =
        entityData.getFlag<SharedFlagsInformation::SharedFlagsInformationType>(DATA_PLAYER_FLAGS_ID, PLAYER_SLEEP_FLAG);
    if (shouldSleep != isSleeping()) {
        if (isSleeping()) {
            stopSleepInBed(true, true, true);
        } else {
            bedPosition = entityData.getPos(DATA_BED_POSITION_ID);
            startSleepInBed(bedPosition.x, bedPosition.y, bedPosition.z);
        }
    }
    if (isSleeping()) {
        sleepCounter++;
        if (sleepCounter > SLEEP_DURATION) {
            sleepCounter = SLEEP_DURATION;
        }
        if (!level->isClientSide) {
            if (!checkBed()) {
                stopSleepInBed(true, true, false);
            } else if (level->isDay()) {
                stopSleepInBed(false, true, true);
            }
        }
    } else if (sleepCounter > 0) {
        sleepCounter++;
        if (sleepCounter >= (SLEEP_DURATION + WAKE_UP_DURATION)) {
            sleepCounter = 0;
        }
    }
    super::tick();

    if (!level->isClientSide) {
        foodData.tick(this);
        //  if (containerMenu != NULL && !containerMenu->stillValid(this)) {
        //      closeContainer();
        //  }
    }
}

int Player::getMaxHealth() {
    return MAX_HEALTH;
}

//
// Use items
//
bool Player::isUsingItem() {
    return !useItem.isNull();
}

ItemInstance* Player::getUseItem() {
    return &useItem;
}

void Player::spawnEatParticles(const ItemInstance* useItem, int count) {
    if (useItem->getUseAnimation() == UseAnim::drink) {
        level->playSound(this, "random.drink", 0.5f, level->random.nextFloat() * 0.1f + 0.9f);
    } else if (useItem->getUseAnimation() == UseAnim::eat) {
        for (int i = 0; i < count; i++) {
            const float xx = -xRot * Mth::PI / 180;
            const float yy = -yRot * Mth::PI / 180;
            Vec3 d((random.nextFloat() - 0.5f) * 0.1f, Mth::random() * 0.1f + 0.1f, 0);
            d.xRot(xx);
            d.yRot(yy);
            Vec3 p((random.nextFloat() - 0.5f) * 0.3f, -random.nextFloat() * 0.6f - 0.3f, 0.6f);
            p.xRot(xx);
            p.yRot(yy);
            p = p.add(x, y + getHeadHeight(), z);
            level->addParticle(PARTICLETYPE(iconcrack), p.x, p.y, p.z, d.x, d.y + 0.05f, d.z, useItem->getItem()->id);
        }
        level->playSound(
            this, "random.eat", .5f + .5f * random.nextInt(2), (random.nextFloat() - random.nextFloat()) * 0.2f + 1.0f
        );
    }
}

void Player::startUsingItem(ItemInstance instance, int duration) {
    if (instance == useItem) return;
    useItem = instance;
    useItemDuration = duration;
    if (!level->isClientSide) {
        setSharedFlag(SharedFlagsInformation::FLAG_USINGITEM, true);
    }
}

void Player::stopUsingItem() {
    if (getCarriedItem() != nullptr && useItem.id == getCarriedItem()->id)
        getCarriedItem()->setAuxValue(useItem.getAuxValue());
    useItem.setNull();
    useItemDuration = 0;
    if (!level->isClientSide) {
        setSharedFlag(SharedFlagsInformation::FLAG_USINGITEM, false);
    }
}

void Player::releaseUsingItem() {
    if (!useItem.isNull()) {
        useItem.releaseUsing(level, this, useItemDuration);
    }
    stopUsingItem();
}

void Player::completeUsingItem() {
    if (!useItem.isNull()) {
        spawnEatParticles(&useItem, 10);

        // Check if the item is valid, and if we should overwrite the
        // inventory item afterwards.
        ItemInstance* selected = inventory->getSelected();
        bool doOverwrite = selected && ItemInstance::matches(&useItem, selected);

        useItem.useTimeDepleted(level, this);

        if (doOverwrite) {
            *selected = useItem;
            if (selected->count == 0) inventory->clearSlot(inventory->selected);
        }

        /*
        int oldCount = useItem.count;
        if (!itemInstance.matches(&useItem)) {
            ItemInstance* selected = inventory->getSelected();
            if (ItemInstance::matches(&useItem, selected)) {
                if (selected) *selected = itemInstance;
                if (itemInstance.count == 0) {
                    inventory->clearSlot(inventory->selected);
                }
            }
        }
        */

        stopUsingItem();
    }
}

int Player::getUseItemDuration() {
    return useItemDuration;
}

int Player::getTicksUsingItem() {
    if (isUsingItem()) {
        return useItem.getUseDuration() - useItemDuration;
    }
    return 0;
}

void Player::travel(float xa, float ya) {
    if (abilities.flying) {
        float ydo = yd;
        float ofs = flyingSpeed;
        flyingSpeed = 0.05f;
        super::travel(xa, ya);
        yd = ydo * 0.6f;
        flyingSpeed = ofs;
    } else {
        super::travel(xa, ya);
    }
}

/*protected*/
bool Player::isImmobile() {
    return health <= 0 || isSleeping();
}

BaseContainerMenu* Player::getMenu(int containerId) {
    if (containerId == InventoryMenu::CONTAINER_ID) return &inventoryMenu;
    if (containerId == ArmorMenu::CONTAINER_ID) return &armorMenu;
    return containerMenu && containerMenu->containerId == containerId ? containerMenu : nullptr;
}

/*protected*/
void Player::closeContainer() {
    BaseContainerMenu* menu = containerMenu;
    containerMenu = nullptr;
    if (menu) menu->onClosed();
}

void Player::resetPos(bool clearMore) {
    if (!isSleeping()) {
        heightOffset = 1.62f;
        setSize(0.6f, 1.8f);
        super::resetPos(clearMore);
    }
    invisible = false;

    if (clearMore) {
        health = getMaxHealth();
        deathTime = 0;
        playerIsSleeping = false;
    }
}

constexpr int MaxStepAside = 3;
constexpr int MaxStepDown = 3;
// Feet a rounding error below the floor would fall through it
constexpr float FloorGap = 0.1f;

static bool isTaken(const AABB& box, const Player* self, const std::vector<Player*>& players) {
    for (unsigned int i = 0; i < players.size(); ++i)
        if (players[i] != self && players[i]->bb.intersects(box)) return true;
    return false;
}

// Lowers the box until there is a floor less than a block below it
static bool lowerToFloor(Level* level, const Player* player, AABB& box) {
    for (int i = 0; i <= MaxStepDown; ++i) {
        if (!level->getCubes(player, box).empty() || level->containsAnyLiquid(box)) return false;

        const AABB below = box.cloneMove(0, -1, 0);
        if (!level->getCubes(player, below).empty()) return true;
        box = below;
    }
    return false;
}

// Puts the box on the floor, which may be a block higher
static bool putOnFloor(Level* level, const Player* player, AABB& box) {
    const AABB higher = box.cloneMove(0, 1, 0);
    if (lowerToFloor(level, player, box)) return true;
    box = higher;
    return lowerToFloor(level, player, box);
}

void Player::stepAsideFrom(const std::vector<Player*>& others) {
    if (!isTaken(bb.expand(0, -(float)MaxStepDown, 0), this, others)) return;

    for (int distance = 1; distance <= MaxStepAside; ++distance)
        for (int xs = -distance; xs <= distance; ++xs)
            for (int zs = -distance; zs <= distance; ++zs) {
                if (Mth::Max(Mth::abs(xs), Mth::abs(zs)) != distance) continue;

                AABB box = bb.cloneMove((float)xs, FloorGap, (float)zs);
                if (putOnFloor(level, this, box) && !isTaken(box, this, others)) {
                    setPos(x + xs, y + box.y0 - bb.y0, z + zs);
                    return;
                }
            }
}

/*protected*/
void Player::updateAi() {
    updateAttackAnim();
}

int Player::getItemInHandIcon(ItemInstance* item, int layer) {
    int icon = item->getIcon();
    if (useItem.id != 0 && item->id == Item::bow->id) {
        int ticksHeld = (item->getUseDuration() - useItemDuration);
        if (ticksHeld >= BowItem::MAX_DRAW_DURATION - 2) {
            return 5 + 8 * 16;
        }
        if (ticksHeld > (2 * BowItem::MAX_DRAW_DURATION) / 3) {
            return 5 + 7 * 16;
        }
        if (ticksHeld > 0) {
            return 5 + 6 * 16;
        }
    }
    return icon;
}

void Player::aiStep() {
    if (!level->isClientSide && level->difficulty == Difficulty::PEACEFUL && health < MAX_HEALTH) {
        if (tickCount % (12 * SharedConstants::TicksPerSecond) == 0) heal(1);
    }
    //inventory.tick();
    oBob = bob;
    // moved the super::aiStep() part to the local player

    float tBob = (float)Mth::sqrt(xd * xd + zd * zd);
    float tTilt = (float)Mth::atan(-yd * 0.2f) * 15.f;
    if (tBob > 0.1f) tBob = 0.1f;
    if (!onGround || health <= 0) tBob = 0;
    if (onGround || health <= 0) tTilt = 0;
    bob += (tBob - bob) * 0.4f;
    tilt += (tTilt - tilt) * 0.8f;

    if (health > 0) {
        EntityList& entities = level->getEntities(this, bb.grow(1, 0, 1));
        for (unsigned int i = 0; i < entities.size(); i++) {
            Entity* e = entities[i];
            if (!e->removed) {
                touch(e);
            }
        }
    }
}

/*private*/
void Player::touch(Entity* entity) {
    entity->playerTouch(this);
}

int Player::getScore() {
    return score;
}

void Player::die(Entity* source) {
    super::die(source);
    this->setSize(0.2f, 0.2f);
    setPos(x, y, z);
    yd = 0.1f;

    if (!abilities.instabuild && !level->getRule(WorldRule::KeepInventory)) {
        // The host drops the items of the guests
        inventory->dropAll(level->isClientSide);
        for (int i = 0; i < NUM_ARMOR; ++i) {
            const ItemInstance* item = getArmor(i);
            if (!item) continue;
            if (!level->isClientSide) drop(new ItemInstance(*item), true);
            setArmor(i, nullptr);
        }
    }

    if (source != nullptr) {
        xd = -(float)Mth::cos((hurtDir + yRot) * Mth::PI / 180) * 0.1f;
        zd = -(float)Mth::sin((hurtDir + yRot) * Mth::PI / 180) * 0.1f;
    } else {
        xd = zd = 0;
    }
    this->heightOffset = 0.1f;
}

void Player::reset() {
    super::reset();
    this->_init();
}

void Player::_init() {
    oBob = bob = 0;
    swinging = 0;
    swingTime = 0;
    score = 0;
}

float Player::getWalkingSpeedModifier() {
    return 1.0f;
}

void Player::awardKillScore(Entity* victim, int score) {
    this->score += score;
}

int Player::getGameType() const {
    return ownGameType == GameType::Undefined ? level->getLevelData()->getGameType() : ownGameType;
}

void Player::setCreative(bool isCreative) {
    abilities.setCreative(isCreative);
    inventory->setCreative(isCreative);
}

void Player::clearItems() {
    inventory->clearItems();
    for (int i = 0; i < NUM_ARMOR; ++i)
        setArmor(i, nullptr);
}

bool Player::isShootable() {
    return true;
}

bool Player::isCreativeModeAllowed() {
    return true;
}

//void Player::drop() {
//    //drop(inventory.removeItem(inventory.selected, 1), false);
//}

void Player::drop(ItemInstance* item) {
    drop(item, false);
}

float Player::getDestroySpeed(Tile* tile) {
    float speed = inventory->getDestroySpeed(tile);
    //if (isUnderLiquid(Material.water)) speed /= 5;
    //if (!onGround) speed /= 5;
    return speed;
}

bool Player::canDestroy(Tile* tile) {
    return inventory->canDestroy(tile);
}

//@SuppressWarnings("unchecked")
void Player::readAdditionalSaveData(const CompoundTag& entityTag) {
    super::readAdditionalSaveData(entityTag);

    if (entityTag.contains("Inventory", TagType::List)) inventory->load(entityTag.getList("Inventory"));

    dimension = entityTag.getInt("Dimension");

    //return;
    if (entityTag.contains("Sleeping") && entityTag.contains("SleepTimer") && entityTag.contains("BedPositionX") &&
        entityTag.contains("BedPositionY") && entityTag.contains("BedPositionZ")) {
        playerIsSleeping = entityTag.getBoolean("Sleeping");
        sleepCounter = entityTag.getShort("SleepTimer");
        bedPosition =
            Pos(entityTag.getInt("BedPositionX"), entityTag.getInt("BedPositionY"), entityTag.getInt("BedPositionZ"));
    } else {
        playerIsSleeping = false;
        bedPosition = Pos(0, 0, 0);
    }

    if (!playerIsSleeping) {
        stopSleepInBed(true, true, false);
        entityData.clearFlag<SharedFlagsInformation::SharedFlagsInformationType>(
            DATA_PLAYER_FLAGS_ID, PLAYER_SLEEP_FLAG
        );
    } else {
        playerIsSleeping = false;
        startSleepInBed(bedPosition.x, bedPosition.y, bedPosition.z);
        entityData.setFlag<SharedFlagsInformation::SharedFlagsInformationType>(DATA_PLAYER_FLAGS_ID, PLAYER_SLEEP_FLAG);
    }
    entityData.set<Pos>(DATA_BED_POSITION_ID, bedPosition);
    if (entityTag.contains("SpawnX") && entityTag.contains("SpawnY") && entityTag.contains("SpawnZ")) {
        respawnPosition.set(entityTag.getInt("SpawnX"), entityTag.getInt("SpawnY"), entityTag.getInt("SpawnZ"));
    }
    playerHasRespawnPosition = respawnPosition.y >= 0;
    ownGameType = PlayerTags::getGameType(entityTag);
}

void Player::addAdditonalSaveData(CompoundTag& entityTag) {
    super::addAdditonalSaveData(entityTag);

    entityTag.put("Inventory", inventory->save());
    entityTag.putInt("Dimension", dimension);
    //return;

    entityTag.putBoolean("Sleeping", isSleeping());
    entityTag.putShort("SleepTimer", sleepCounter);
    entityTag.putInt("BedPositionX", bedPosition.x);
    entityTag.putInt("BedPositionY", bedPosition.y);
    entityTag.putInt("BedPositionZ", bedPosition.z);

    entityTag.putInt("SpawnX", respawnPosition.x);
    entityTag.putInt("SpawnY", respawnPosition.y);
    entityTag.putInt("SpawnZ", respawnPosition.z);
    PlayerTags::setGameType(entityTag, ownGameType);
    if (!name.empty()) entityTag.putString(PlayerTags::Name, name);
}

//static Pos getRespawnPosition(Level level, CompoundTag entityTag) {
//    if (entityTag.contains("SpawnX") && entityTag.contains("SpawnY") && entityTag.contains("SpawnZ")) {
//        return /*new*/ Pos(entityTag.getInt("SpawnX"), entityTag.getInt("SpawnY"), entityTag.getInt("SpawnZ"));
//    }
//    return level.getSharedSpawnPos();
//}

void Player::startCrafting(int x, int y, int z, int tableSize) {}

void Player::startStonecutting(int x, int y, int z) {}

void Player::openFurnace(FurnaceTileEntity* e) {}

void Player::take(Entity* e, int orgCount) {}

float Player::getHeadHeight() {
    return 0.12f; // heightOffset; // 0.12f;
}

/*protected*/
void Player::setDefaultHeadHeight() {
    heightOffset = 1.62f;
}

bool Player::isHurt() {
    return health > 0 && health < getMaxHealth();
}

bool Player::isSparedFrom(const DamageSource& source) {
    if (source.getCause() == DamageCause::Fall) return !level->getRule(WorldRule::FallDamage);
    Entity* attacker = source.getAttacker();
    return level->adventureSettings.noPvP && attacker && attacker != this && attacker->isPlayer();
}

bool Player::hurt(const DamageSource& source, int dmg) {
    if (abilities.invulnerable || isSparedFrom(source)) return false;

    noActionTime = 0;
    if (health <= 0) return false;
    if (isSleeping() && !level->isClientSide) {
        stopSleepInBed(true, true, false);
    }

    Entity* sourceEntity = source.getEntity();
    if (sourceEntity != nullptr && (sourceEntity->getCreatureBaseType() == MobTypes::BaseEnemy ||
                                    sourceEntity->getEntityTypeId() == EntityTypes::IdArrow)) {

        if (sourceEntity->isMob() && level->adventureSettings.noMvP) return false;

        if (level->difficulty == Difficulty::PEACEFUL)
            dmg = 0;
        else if (level->difficulty == Difficulty::EASY)
            dmg = dmg / 3 + 1;
        else if (level->difficulty == Difficulty::HARD)
            dmg = dmg * 3 / 2;
        else if (level->difficulty == Difficulty::NIGHTMARE)
            dmg *= 2;
    }

    if (dmg == 0) return false;

    //   Entity* attacker = source;
    //   //if (attacker instanceof Arrow) {
    //   //    if (((Arrow) attacker).owner != NULL) {
    //   //        attacker = ((Arrow) attacker).owner;
    //   //    }
    //   //}
    const bool isHurt = super::hurt(source, dmg);
    if (health <= 0) level->playerDied(*this, source);
    return isHurt;
}

void Player::kill() {
    if (health <= 0) return;
    stopSleepInBed(true, true, false);
    health = 0;
    level->playSound(this, getDeathSound(), getSoundVolume(), getVoicePitch());
    die(nullptr);
    level->playerDied(*this, DamageSource(DamageCause::Override));
}

void Player::interact(Entity* entity) {
    ItemInstance* item = inventory->getSelected();
    const int count = item ? item->count : 0;
    const int aux = item ? item->getAuxValue() : 0;

    if (!entity->interact(this) && item && entity->isMob()) item->interactEnemy((Mob*)entity, this);

    if (!item) return;
    if (abilities.instabuild) {
        item->count = count;
        item->setAuxValue(aux);
    } else if (item->count <= 0) {
        inventory->clearSlot(inventory->selected);
    }
}

//void Player::swing() {
//  if (!swinging || swingTime >= 3 || swingTime < 0) {
//      swingTime = -1;
//      swinging = true;
//  }

//level->raknetInstance->send(owner, new AnimatePacket(AnimatePacket::Swing, this));
//}
//}

void Player::attack(Entity* entity) {
    int dmg = inventory->getAttackDamage(entity);
    if (dmg > 0) {
        entity->hurt(DamageSource(DamageCause::EntityAttack, this), dmg);
        ItemInstance* item = inventory->getSelected();
        if (item != nullptr && entity->isMob() && abilities.instabuild != true) {
            item->hurtEnemy((Mob*)entity, this);
            if (item->count <= 0) {
                //item->snap(this);
                inventory->clearSlot(inventory->selected);
            }
        }
    }
}

void Player::respawn() {}

/*protected static*/
void Player::animateRespawn(Player* player, Level* level) {
    //for (int i = 0; i < 45; i++) {
    //    float angle = i * Mth::PI * 4.0f / 25.0f;
    //    float xo = Mth::cos(angle) * .7f;
    //    float zo = Mth::sin(angle) * .7f;
    //}
}

/*virtual*/
void Player::animateRespawn() {}

//void carriedChanged(ItemInstance carried) {
//}
ItemInstance* Player::getCarriedItem() {
    return inventory->getSelected();
}

void Player::remove() {
    invisible = true;
    super::remove();
}

//@Override
bool Player::isInWall() {
    return super::isInWall();
}

bool Player::hasResource(int id) {
    return inventory->hasResource(id);
}

/**
    * This method is currently only relevant to client-side players. It will
    * try to load the messageId from the language file and display it to the
    * client.
    */
void Player::displayClientMessage(const std::string& messageId) {}

Pos Player::getRespawnPosition() {
    return respawnPosition;
}

void Player::setRespawnPosition(const Pos& respawnPosition) { // @attn WARNING CHECK THIS THROUGH @fix @todo: rewrite
    if (respawnPosition.y < 0) {
        playerHasRespawnPosition = false;
    } else {
        playerHasRespawnPosition = true;
    }
    this->respawnPosition = respawnPosition;
}

bool Player::isPlayer() {
    return true;
}

/*static*/
bool Player::isPlayer(Entity* e) {
    return e && e->isPlayer();
}

Player* Player::asPlayer(Entity* e) {
    return isPlayer(e) ? (Player*)e : nullptr;
}

void Player::openContainer(ChestTileEntity* container) {}

void Player::tileEntityDestroyed(int tileEntityId) {

    if (!containerMenu) return;

    if (containerMenu->tileEntityDestroyedIsInvalid(tileEntityId)) closeContainer();
}

bool Player::canUseCarriedItemWhileMoving() {
    ItemInstance* item = getCarriedItem();
    return item && (item->id == Item::bow->id || item->getItem()->isFood());
}

void Player::handleEntityEvent(char id) {
    if (id == EntityEvent::USE_ITEM_COMPLETE) {
        completeUsingItem();
    } else {
        super::handleEntityEvent(id);
    }
}

ItemInstance* Player::getSelectedItem() {
    return inventory->getSelected();
}

bool Player::hasRespawnPosition() {
    return playerHasRespawnPosition;
}

void Player::openTextEdit(TileEntity* tileEntity) {
    // Do nothing on the server, this is a client thing :)
}

//
int Player::getArmorTypeHash() {
    return (armor[0].id) + (armor[1].id << 8) + (armor[2].id << 16) + (armor[3].id << 24);
}
