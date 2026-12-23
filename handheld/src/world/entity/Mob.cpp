#include "Mob.h"

#include <cmath>

#include "player/Player.h"
#include "SharedFlags.h"
#include "item/ItemEntity.h"
#include "../Difficulty.h"
#include "../entity/EntityEvent.h"
#include "../level/Level.h"
#include "../level/material/Material.h"
#include "../level/tile/Tile.h"
#include "../../util/Mth.h"
#include "../../util/Random.h"
#include "../../util/PerfTimer.h"
#include "../../platform/time.h"

#include "../../nbt/Tag.h"

#include "../../network/RakNetInstance.h"
#include "../../network/packet/MoveEntityPacket.h"
#include "ai/control/BodyControl.h"
#include "ai/control/JumpControl.h"
#include "ai/control/LookControl.h"
#include "ai/control/MoveControl.h"
#include "ai/PathNavigation.h"
#include "ai/Sensing.h"
#include "ai/goal/GoalSelector.h"
#include "../../network/packet/SetEntityMotionPacket.h"
#include "../item/ArmorItem.h"

constexpr int BurnTimeAtGuest = 8 * SharedConstants::TicksPerSecond;
constexpr int GrudgeTime = 3 * SharedConstants::TicksPerSecond;
constexpr int HurtByPlayerTime = 5 * SharedConstants::TicksPerSecond;
// How far a rider looks aside of its mount, and the share of it that the body turns
constexpr float MaxRiderLook = 90;
constexpr float RiderBodyShare = 1 / 3.0f;

Mob::Mob(Level* level)
    : super(level),
      textureName("mob/char.png"),
      modelName(""),
      sentPosAge(entityId % SharedConstants::TicksPerSecond),
      sentMotionAge(entityId % SharedConstants::TicksPerSecond) {
    entityData.define(SharedFlagsInformation::DATA_SHARED_FLAGS_ID, (SynchedEntityData::TypeChar)0);
    entityData.define(DATA_AIR_SUPPLY_ID, (SynchedEntityData::TypeShort)TOTAL_AIR_SUPPLY);

    _init();
    health = getMaxHealth();

    blocksBuilding = true;
    ambientSoundTime = -level->random.nextInt(100);

    rotA = (float)(Mth::random() + 1) * 0.01f;
    setPos(x, y, z);
    timeOffs = (float)Mth::random() * 12398;
    yRot = (float)(Mth::random() * Mth::PI * 2);
    alignToRotation();

    this->footSize = 0.5f;
}

Mob::~Mob() {
    //LOGI("destroying an entity! {}\n", static_cast<const void*>(this));
}

float Mob::getWalkingSpeedModifier() {
    float speed = 0.7f; // is 1.0f in desktop Minecraft

    //if (hasEffect(MobEffect.movementSpeed)) {
    //  speed *= 1.0f + .2f * (getEffect(MobEffect.movementSpeed).getAmplifier() + 1);
    //}
    //if (hasEffect(MobEffect.movementSlowdown)) {
    //  speed *= 1.0f - .15f * (getEffect(MobEffect.movementSlowdown).getAmplifier() + 1);
    //}
    return speed;
}

bool Mob::canSee(Entity* target) {
    const Vec3 eyes(x, y + getHeadHeight(), z);
    const Vec3 targetEyes(target->x, target->y + target->getHeadHeight(), target->z);
    return !level->clip(eyes, targetEyes).isHit();
}

std::string Mob::getTexture() {
    return textureName;
}

bool Mob::isPickable() {
    return !removed;
}

bool Mob::isPushable() {
    return !removed && !isImmobile();
}

// Two mobs against a wall would push each other back for ever, so there only the newer one gives way
void Mob::push(Entity* e) {
    const bool atWall = horizontalCollision || e->horizontalCollision;
    if (!atWall || !e->isMob() || isPlayer() || e->isPlayer()) {
        super::push(e);
        return;
    }
    Entity* older = entityId < e->entityId ? this : e;
    const float xd = older->xd, zd = older->zd;
    super::push(e);
    older->xd = xd;
    older->zd = zd;
}

// A player pushes the mobs around it, and mobs leave that to the player
void Mob::pushEntities() {
    if (isImmobile()) return;
    const EntityList& nearby = level->getEntities(this, bb.grow(0.2f, 0, 0.2f));
    for (Entity* e : nearby) {
        if (!e->isPushable() || (e->isPlayer() && !isPlayer())) continue;
        e->push(this);
    }
}

float Mob::getHeadHeight() {
    return bbHeight * 0.85f;
}

float Mob::getVoicePitch() {
    if (isBaby()) {
        return (random.nextFloat() - random.nextFloat()) * 0.2f + 1.5f;
    }
    return (random.nextFloat() - random.nextFloat()) * 0.2f + 1.0f;
}

int Mob::getAmbientSoundInterval() {
    return 8 * SharedConstants::TicksPerSecond;
}

void Mob::playAmbientSound() {
    const char* ambient = getAmbientSound();
    if (ambient != nullptr) {
        level->playSound(this, ambient, getSoundVolume(), getVoicePitch());
    }
}

void Mob::baseTick() {
    const int fireTime = onFire;
    if (!level->isClientSide) {
        setSharedFlag(SharedFlagsInformation::FLAG_ONFIRE, onFire > 0);
    }

    oAttackAnim = attackAnim;
    super::baseTick();
    // A guest hears only that the mob burns, and counts the time itself
    if (level->isClientSide && getSharedFlag(SharedFlagsInformation::FLAG_ONFIRE)) {
        onFire = fireTime > 1 ? fireTime - 1 : BurnTimeAtGuest;
    }

    TIMER_PUSH("mobBaseTick");

    if (isAlive() && ((ambientSoundTime++ & 15) == 0) && random.nextInt(2000) < ambientSoundTime) {
        ambientSoundTime = -getAmbientSoundInterval();
        playAmbientSound();
    }

    if (isAlive() && isInWall()) {
        hurt(DamageSource(DamageCause::Suffocation), 1);
    }

    if (isAlive() && isUnderLiquid(Material::water) && !isWaterMob()) {
        airSupply--;
        if (airSupply == -20) {
            airSupply = 0;
            for (int i = 0; i < 8; i++) {
                float xo = random.nextFloat() - random.nextFloat();
                float yo = random.nextFloat() - random.nextFloat();
                float zo = random.nextFloat() - random.nextFloat();
                level->addParticle(PARTICLETYPE(bubble), x + xo, y + yo, z + zo, xd, yd, zd);
            }
            hurt(DamageSource(DamageCause::Drowning), 2);
        }
        if (!level->isClientSide && isRiding() && getRiding()->isMob()) stopRiding();
    } else {
        airSupply = airCapacity;
    }

    oTilt = tilt;
    if (attackTime > 0) attackTime--;
    if (hurtTime > 0) hurtTime--;
    if (invulnerableTime > 0) invulnerableTime--;
    if (hurtByPlayerTime > 0) hurtByPlayerTime--;
    if (playerPushTime > 0) playerPushTime--;

    if (health <= 0) {
        deathTime++;
        if (deathTime > SharedConstants::TicksPerSecond) {
            beforeRemove();
            remove();
            for (int i = 0; i < 20; i++) {
                float xa = (2.0f * random.nextFloat() - 1.0f) * (2.0f * random.nextFloat() - 1.0f) * 0.02f;
                float ya = (2.0f * random.nextFloat() - 1.0f) * (2.0f * random.nextFloat() - 1.0f) * 0.02f;
                float za = (2.0f * random.nextFloat() - 1.0f) * (2.0f * random.nextFloat() - 1.0f) * 0.02f;
                level->addParticle(
                    PARTICLETYPE(explode), x + random.nextFloat() * bbWidth * 2 - bbWidth,
                    y + random.nextFloat() * bbHeight, z + random.nextFloat() * bbWidth * 2 - bbWidth, xa, ya, za
                );
            }
        }
    }

    yBodyRotO = yBodyRot;
    yHeadRotO = yHeadRot;
    yRotO = yRot;
    xRotO = xRot;

    forgetLastHurtByMob();

    TIMER_POP();

    if (!level->isClientSide) {
        // Movement packets are unreliable, so the state of a still mob is repeated once a second.
        const int sendInterval = autoSendPosRot ? getSendInterval() : 1;
        if (autoSendPosRot) {
            // The protocol has one yaw; guests turn the body after the walk themselves
            const float yaw = controlsBody() ? yHeadRot : yRot;
            const bool changed = std::abs(x - sentX) > .1f || std::abs(y - sentY) > .05f || std::abs(z - sentZ) > .1f ||
                                 std::abs(sentRotX - xRot) > MinSentTurn || std::abs(sentRotY - yaw) > MinSentTurn;
            ++sentPosAge;
            if (sentPosAge >= SharedConstants::TicksPerSecond || (changed && sentPosAge >= sendInterval)) {
                MoveEntityPacket_PosRot packet(this);
                packet.yRot = yaw;
                level->raknetInstance->send(packet);
                sentX = x;
                sentY = y;
                sentZ = z;
                sentRotX = xRot;
                sentRotY = yaw;
                sentPosAge = 0;
            }
        }

        // A guest sends the motion of its player itself; what the host does to it goes in onPushed
        if (!isMovedHere()) return;

        float ddx = std::abs(xd - sentXd);
        float ddy = std::abs(yd - sentYd);
        float ddz = std::abs(zd - sentZd);
        const float max = 0.02f;
        const float diff = ddx * ddx + ddy * ddy + ddz * ddz;
        const bool repeat = autoSendPosRot && ++sentMotionAge >= SharedConstants::TicksPerSecond;
        const bool due = !autoSendPosRot || sentMotionAge >= sendInterval || diff > MinSentKnock * MinSentKnock;
        if (repeat || (due && diff > max * max) || (diff > 0 && xd == 0 && yd == 0 && zd == 0)) {
            sentXd = xd;
            sentYd = yd;
            sentZd = zd;
            sentMotionAge = 0;
            SetEntityMotionPacket packet(this);
            level->raknetInstance->send(packet);
            //LOGI("Motion-packet: {}\n", entityId);
        }
    }
}

void Mob::spawnAnim() {
    /*
    for (int i = 0; i < 20; i++) {
    float xa = random.nextGaussian() * 0.02;
    float ya = random.nextGaussian() * 0.02;
    float za = random.nextGaussian() * 0.02;
    float dd = 10;
    level.addParticle(PARTICLETYPE(explode), x + random.nextFloat() * bbWidth * 2 - bbWidth - xa * dd, y + random.nextFloat() * bbHeight - ya * dd, z + random.nextFloat() * bbWidth * 2 - bbWidth - za
    * dd, xa, ya, za);
    }
    */
}

// Guests show a mob between its moves, so every other tick is smooth for a mob near a player
int Mob::getSendInterval() {
    return level->getNearestPlayer(this, NearPlayerDistance) ? 2 : 4;
}

void Mob::lerpTo(float x, float y, float z, float yRot, float xRot, int steps) {
    MovementBuffer::State state;
    state.x = x;
    state.y = y + heightOffset;
    state.z = z;
    state.yRot = yRot;
    state.xRot = xRot;
    if (!movement.add(getTimeS(), state)) moveTo(x, y, z, yRot, xRot);
}

void Mob::lerpSteps(float x, float y, float z, float yRot, float xRot, int steps) {
    lx = x;
    ly = y + heightOffset;
    lz = z;
    lyr = yRot;
    lxr = xRot;

    lSteps = steps;
}

void Mob::superTick() {
    super::tick();
}

void Mob::tick() {
    updateBabySize();
    super::tick();

    if (arrowCount > 0) {
        if (removeArrowTime <= 0) {
            removeArrowTime = 20 * 3;
        }
        removeArrowTime--;
        if (removeArrowTime <= 0) {
            arrowCount--;
        }
    }

    if (lSteps > 0) {
        float xt = x + (lx - x) / lSteps;
        float yt = y + (ly - y) / lSteps;
        float zt = z + (lz - z) / lSteps;

        float yrd = lyr - yRot;
        while (yrd < -180)
            yrd += 360;
        while (yrd >= 180)
            yrd -= 360;

        yRot += (yrd) / lSteps;
        xRot += (lxr - xRot) / lSteps;

        lSteps--;
        this->setPos(xt, yt, zt);
        this->setRot(yRot, xRot);
    }

    MovementBuffer::State shown;
    const bool moved = movement.get(getTimeS(), shown);
    if (moved) {
        float turn = shown.yRot - yRot;
        while (turn < -180)
            turn += 360;
        while (turn >= 180)
            turn -= 360;
        yRot += turn;
        xRot = shown.xRot;
    }

    aiStep();

    // Its own physics would only move it away from where the other instance says it is
    if (moved) setPos(shown.x, shown.y, shown.z);

    if (!controlsBody()) yHeadRot = yRot;
    if (isRiding() && getRiding()->isMob())
        turnWithMount(*(Mob*)getRiding());
    else if (controlsBody())
        bodyControl->clientTick();
    else
        updateBodyRot();

    while (yRot - yRotO < -180)
        yRotO -= 360;
    while (yRot - yRotO >= 180)
        yRotO += 360;

    while (yHeadRot - yHeadRotO < -180)
        yHeadRotO -= 360;
    while (yHeadRot - yHeadRotO >= 180)
        yHeadRotO += 360;

    while (yBodyRot - yBodyRotO < -180)
        yBodyRotO -= 360;
    while (yBodyRot - yBodyRotO >= 180)
        yBodyRotO += 360;

    while (xRot - xRotO < -180)
        xRotO -= 360;
    while (xRot - xRotO >= 180)
        xRotO += 360;

    updateWalkAnim();
}

// The body turns after the walk, and keeps within 75 degrees of the head
void Mob::updateBodyRot() {
    const float xd = x - xo;
    const float zd = z - zo;
    float yBodyRotT = yBodyRot;
    if (xd * xd + zd * zd > 0.05f * 0.05f) {
        yBodyRotT = Mth::atan2(zd, xd) * Mth::RADDEG - 90;
    }
    if (attackAnim > 0) {
        yBodyRotT = yRot;
    }
    yBodyRot += Mth::wrapDegrees(yBodyRotT - yBodyRot) * 0.3f;

    float headDiff = Mth::wrapDegrees(yRot - yBodyRot);
    if (headDiff < -75) headDiff = -75;
    if (headDiff >= 75) headDiff = +75;
    yBodyRot = yRot - headDiff;
    if (headDiff * headDiff > 50 * 50) {
        yBodyRot += headDiff * 0.2f;
    }
}

// A rider sits the way its mount goes, turned a little to where it looks
void Mob::turnWithMount(const Mob& mount) {
    const float look = Mth::clamp(Mth::wrapDegrees(yHeadRot - mount.yBodyRot), -MaxRiderLook, MaxRiderLook);
    yHeadRot = mount.yBodyRot + look;
    yBodyRot = mount.yBodyRot + look * RiderBodyShare;
    // It gets off forward
    if (controlsBody()) yRot = yBodyRot;
}

void Mob::setSize(float w, float h) {
    super::setSize(w, h);
}

void Mob::setAdultSize(float w, float h) {
    adultWidth = w;
    adultHeight = h;
    setSize(w, h);
    updateBabySize();
}

void Mob::updateBabySize() {
    if (adultWidth <= 0 || isBaby() == sizedAsBaby) return;
    sizedAsBaby = !sizedAsBaby;
    const float scale = sizedAsBaby ? 0.5f : 1.0f;
    setSize(adultWidth * scale, adultHeight * scale);
}

void Mob::rideTick() {
    super::rideTick();
    fallDistance = 0;
}

void Mob::heal(int heal) {
    if (health <= 0) return;
    health = Mth::Min(health + heal, getMaxHealth());
    invulnerableTime = invulnerableDuration / 2;
}

bool Mob::hurt(const DamageSource& source, int dmg) {
    if (level->isClientSide) return false;
    noActionTime = 0;
    if (health <= 0) return false;

    this->walkAnimSpeed = 1.5f;

    // Also of a hit that does nothing because it comes too soon after another
    rememberAttacker(source);

    const bool isProtected = invulnerableTime > invulnerableDuration / 2.0f;
    const bool isPlayerBlow = isBlowOfPlayer(source);
    const bool canPush = !isPlayerBlow || playerPushTime == 0;
    // A blow of a player is felt whatever hurt the mob before: fire, an arrow or another mob
    const bool isFelt = !isProtected || (isPlayerBlow && canPush);
    if (!isProtected) {
        lastHurt = dmg;
        lastHealth = health;
        invulnerableTime = invulnerableDuration;
        actuallyHurt(source, dmg);
    } else if (dmg > lastHurt) {
        actuallyHurt(source, dmg - lastHurt);
        lastHurt = dmg;
    } else if (!isFelt) {
        return false;
    }
    if (isFelt) hurtTime = hurtDuration = 10;

    hurtDir = 0;

    catchFireFrom(source);

    if (isFelt) {
        level->broadcastEntityEvent(this, EntityEvent::HURT);
        markHurt();
        if (source.getEntity() == nullptr)
            hurtDir = (int)(Mth::random() * 2.0f) * 180.0f;
        else if (canPush)
            pushFrom(source.getEntity(), dmg);
        if (isPlayerBlow && canPush) playerPushTime = invulnerableDuration / 2;
    }

    if (health <= 0) {
        if (isFelt) level->playSound(this, getDeathSound(), getSoundVolume(), getVoicePitch());
        die(source.getEntity());
    } else {
        if (isFelt) level->playSound(this, getHurtSound(), getSoundVolume(), getVoicePitch());
    }

    return true;
}

// By hand or with an arrow; blows between players keep the common protection
bool Mob::isBlowOfPlayer(const DamageSource& source) {
    const DamageCause cause = source.getCause();
    return !isPlayer() && (cause == DamageCause::EntityAttack || cause == DamageCause::Projectile) &&
           source.getAttacker() != nullptr && source.getAttacker()->isPlayer();
}

void Mob::pushFrom(Entity* source, int dmg) {
    float xd = source->x - x;
    float zd = source->z - z;
    while (xd * xd + zd * zd < 0.0001) {
        xd = (Mth::random() - Mth::random()) * 0.01f;
        zd = (Mth::random() - Mth::random()) * 0.01f;
    }
    hurtDir = (float)(std::atan2(zd, xd) * Mth::RADDEG) - yRot;
    knockback(source, dmg, xd, zd);
}

void Mob::rememberAttacker(const DamageSource& source) {
    Entity* attacker = source.getAttacker();
    if (attacker == nullptr) return;
    if (attacker != this && attacker->isMob()) setLastHurtByMob((Mob*)attacker);
    if (!attacker->isPlayer()) return;
    hurtByPlayerTime = HurtByPlayerTime;
    if (level->difficulty == Difficulty::NIGHTMARE) persistent = true;
}

void Mob::catchFireFrom(const DamageSource& source) {
    const bool isBurning = (source.getEntity() != nullptr && source.getEntity()->isOnFire()) ||
                           (source.getAttacker() != nullptr && source.getAttacker()->isOnFire());
    if (isBurning) setOnFire(2 * Difficulty::getDanger(level->difficulty));
}

void Mob::actuallyHurt(const DamageSource& source, int dmg) {
    if (!source.bypassesArmor()) {
        dmg = getDamageAfterArmorAbsorb(dmg);
    }
    health -= dmg;
}

float Mob::getSoundVolume() {
    return 1;
}

const char* Mob::getAmbientSound() {
    return nullptr;
}

std::string Mob::getHurtSound() {
    return "random.hurt";
}

std::string Mob::getDeathSound() {
    return "random.hurt";
}

void Mob::knockback(Entity* source, int dmg, float xd, float zd) {
    if (random.nextFloat() < attributes.knockbackResistance.getValue()) return;

    float dd = Mth::invSqrt(xd * xd + zd * zd);
    float pow = 0.4f;

    this->xd *= 0.5f;
    this->yd *= 0.5f;
    this->zd *= 0.5f;

    this->xd -= xd * dd * pow;
    this->yd += 0.4f;
    this->zd -= zd * dd * pow;

    if (this->yd > 0.4f) this->yd = 0.4f;
    onPushed();
}

void Mob::die(Entity* source) {
    if (deathScore > 0 && source != nullptr) source->awardKillScore(this, deathScore);

    if (!level->isClientSide) {
        if (givesLoot()) dropDeathLoot();
        level->broadcastEntityEvent(this, EntityEvent::DEATH);
    }
}

void Mob::dropDeathLoot() {
    int loot = getDeathLoot();
    if (loot > 0) {
        int count = random.nextInt(3);
        for (int i = 0; i < count; i++)
            spawnAtLocation(loot, 1);
    }
}

int Mob::getDeathLoot() {
    return 0;
}

void Mob::moveTo(float x, float y, float z, float yRot, float xRot) {
    super::moveTo(x, y, z, yRot, xRot);
    alignToRotation();
}

void Mob::alignToRotation() {
    yBodyRot = yBodyRotO = yRot;
    yHeadRot = yHeadRotO = yRot;
}

void Mob::reset() {
    super::reset();
    this->_init();
}

void Mob::_init() {
    yBodyRot = 0;
    yBodyRotO = 0;
    rotOffs = 0;
    fallTime = 0;
    lastHurt = 0;
    deathTime = 0;
    attackTime = 0;
    tilt = 0;
    oTilt = 0;
    hurtDuration = 0;
    hurtTime = 0;
    hurtDir = 0;
    noActionTime = 0;
    xxa = 0;
    yya = 0;
    yRotA = 0;

    health = 10;
    lastHealth = 20;
}

void Mob::causeFallDamage(float distance) {
    int dmg = (int)ceil((distance - 3));

    if (dmg > 0) {
        level->playSound(this, (dmg > 4) ? "damage.fallbig" : "damage.fallsmall", 0.75f, 1);

        hurt(DamageSource(DamageCause::Fall), dmg);

        int t = level->getTile(Mth::floor(x), Mth::floor(y - 0.2f - this->heightOffset), Mth::floor(z));
        if (t > 0) {
            const Tile::SoundType* soundType = Tile::tiles[t]->soundType;
            level->playSound(
                this, soundType->getStepSound(), soundType->getVolume() * 0.5f, soundType->getPitch() * 0.75f
            );
        }
    }
}

void Mob::travel(float xa, float ya) {
    if (isInWater()) {
        float yo = y;
        moveRelative(xa, ya, 0.02f);
        move(xd, yd, zd);

        xd *= 0.80f;
        yd *= 0.80f;
        zd *= 0.80f;
        yd -= 0.02f;

        if (horizontalCollision && isFree(xd, yd + 0.6f - y + yo, zd)) {
            yd = 0.3f;
        }
    } else if (isInLava()) {
        float yo = y;
        moveRelative(xa, ya, 0.02f);
        move(xd, yd, zd);
        xd *= 0.50f;
        yd *= 0.50f;
        zd *= 0.50f;
        yd -= 0.02f;

        if (horizontalCollision && isFree(xd, yd + 0.6f - y + yo, zd)) {
            yd = 0.3f;
        }
    } else {
        const float friction = getFriction();
        float friction2 = (0.6f * 0.6f * 0.91f * 0.91f * 0.6f * 0.91f) / (friction * friction * friction);
        // MoveControl sets the speed of an AI mob
        const float landSpeed = useNewAi() ? speed : walkingSpeed;
        moveRelative(xa, ya, (onGround ? landSpeed * friction2 : flyingSpeed));

        //@todo: make it easier to climb ladders
        if (onLadder()) {
            this->fallDistance = 0;
            if (yd < -0.15) yd = -0.15f;
            if (isSneaking() && yd < 0) yd = 0;
        }

        move(xd, yd, zd);

        //@todo: make it easier to climb ladders
        if (horizontalCollision && onLadder()) {
            yd = 0.2f;
        }

        yd -= 0.08f;
        yd *= 0.98f;
        xd *= friction;
        zd *= friction;
    }
}

// The share of its speed that a mob keeps for the next tick
float Mob::getFriction() {
    const float airFriction = 0.91f;
    if (!onGround) return airFriction;

    const int xt = Mth::floor(x);
    const int zt = Mth::floor(z);
    // Snow has no box, so the feet stand in it, on what it covers
    int t = level->getTile(xt, Mth::floor(bb.y0 + 0.1f), zt);
    if (t != Tile::topSnow->id) t = level->getTile(xt, Mth::floor(bb.y0 - 0.1f), zt);
    return (t > 0 ? Tile::tiles[t]->friction : 0.6f) * airFriction;
}

void Mob::updateWalkAnim() {
    walkAnimSpeedO = walkAnimSpeed;
    if (isRiding()) return;

    float factor = walkAnimFactor;
    if (isOnFire() || hurtTime > 0) factor *= 1.5f;
    if (!onGround && yd > 0) factor *= 0.35f;

    float xxd = x - xo;
    float zzd = z - zo;
    float wst = Mth::sqrt(xxd * xxd + zzd * zzd) * 4;
    // The legs also move while it turns on the spot
    if (wst == 0) wst = Mth::Min(Mth::abs(yBodyRot - yBodyRotO) * 0.05f, 0.5f);
    if (wst > 1) wst = 1;
    walkAnimSpeed += (wst * factor - walkAnimSpeed) * 0.4f;
    walkAnimPos += walkAnimSpeed;
}

bool Mob::onLadder() {
    int xt = Mth::floor(x);
    int yt = Mth::floor(bb.y0);
    int zt = Mth::floor(z);
    return level->getTile(xt, yt, zt) == Tile::ladder->id || level->getTile(xt, yt + 1, zt) == Tile::ladder->id;
}

bool Mob::isShootable() {
    return true;
}

void Mob::addAdditonalSaveData(CompoundTag& entityTag) {
    entityTag.putShort("Health", (short)health);
    entityTag.putShort("HurtTime", (short)hurtTime);
    entityTag.putShort("DeathTime", (short)deathTime);
    entityTag.putShort("AttackTime", (short)attackTime);
    entityTag.putBoolean("Persistent", persistent);
    if (useNewAi()) {
        entityTag.putFloat("BodyRot", yBodyRot);
        entityTag.put("Attributes", attributes.save());
    }
    for (int i = 0; i < NUM_ARMOR; i++) {
        if (armor[i].isNull()) continue;
        entityTag.put("Armor", ItemInstance::saveList(armor, NUM_ARMOR));
        break;
    }

    //if (isPlayer()) LOGI("Saving {}, {}, {}, {}\n", health, hurtTime, deathTime, attackTime);
}

void Mob::readAdditionalSaveData(const CompoundTag& tag) {
    alignToRotation();
    if (tag.contains("BodyRot", TagType::Float)) yBodyRot = yBodyRotO = tag.getFloat("BodyRot");
    attributes.load(tag.getList("Attributes"));
    health = tag.getShort("Health");
    hurtTime = tag.getShort("HurtTime");
    deathTime = tag.getShort("DeathTime");
    attackTime = tag.getShort("AttackTime");
    persistent = tag.getBoolean("Persistent");
    if (tag.contains("Armor", TagType::List)) ItemInstance::loadList(tag.getList("Armor"), armor, NUM_ARMOR);

    //if (isPlayer()) LOGI("Reading {}, {}, {}, {}\n", health, hurtTime, deathTime, attackTime);
}

void Mob::animateHurt() {
    hurtTime = hurtDuration = 10;
    hurtDir = 0;
}

bool Mob::isAlive() {
    return !removed && health > 0;
}

bool Mob::isWaterMob() {
    return false;
}

void Mob::aiStep() {
    //@todo? 30 lines of code here in java version

    TIMER_PUSH("ai");
    if (isImmobile()) {
        jumping = false;
        xxa = 0;
        yya = 0;
        yRotA = 0;
    } else {
        if (!interpolateOnly()) {
            if (useNewAi()) {
                TIMER_PUSH("newAi");
                newServerAiStep();
                TIMER_POP();
            } else {
                TIMER_PUSH("oldAi");
                updateAi();
                TIMER_POP();
            }
        }
    }
    TIMER_POP_PUSH("move");

    bool inWater = isInWater();
    bool inLava = isInLava();

    // An AI mob jumps again no sooner than 10 ticks after leaving the ground
    const bool jumpDelayed = useNewAi();
    if (noJumpDelay > 0) noJumpDelay--;
    if (jumping) {
        if (inWater) {
            yd += 0.04f;
        } else if (inLava) {
            yd += 0.04f;
        } else if (onGround && (!jumpDelayed || noJumpDelay == 0)) {
            jumpFromGround();
            if (jumpDelayed) noJumpDelay = 10;
        }
    } else {
        noJumpDelay = 0;
    }

    xxa *= 0.98f;
    yya *= 0.98f;
    yRotA *= 0.9f;

    if (isRiding()) {
        // The mount carries it
    } else if (useNewAi()) {
        travel(xxa, yya);
    } else {
        float normalSpeed = walkingSpeed;
        float normalAirControllSpeed = flyingSpeed;
        walkingSpeed *= getWalkingSpeedModifier();
        flyingSpeed *= getWalkingSpeedModifier();
        travel(xxa, yya);
        walkingSpeed = normalSpeed;
        flyingSpeed = normalAirControllSpeed;
    }

    TIMER_POP_PUSH("push");
    pushEntities();
    TIMER_POP();
}

/*protected*/
// A mob without goals stands still; the player reads its input here
void Mob::updateAi() {}

void Mob::newServerAiStep() {
    noActionTime++;
    turnEasing.tick();

    TIMER_PUSH("checkDespawn");
    checkDespawn();
    jumping = false;

    TIMER_POP_PUSH("sensing");
    sensing->tick();

    TIMER_POP_PUSH("targetSelector");
    targetSelector->tick();

    TIMER_POP_PUSH("goalSelector");
    goalSelector->tick();

    TIMER_POP_PUSH("navigation");
    navigation->tick();

    TIMER_POP_PUSH("controls");
    moveControl->tick();
    lookControl->tick();
    jumpControl->tick();

    TIMER_POP();
}

bool Mob::isImmobile() {
    return health <= 0;
}

void Mob::jumpFromGround() {
    yd = 0.42f;
}

bool Mob::removeWhenFarAway() {
    return true;
}

void Mob::setPersistent() {
    persistent = true;
}

int Mob::getMaxHeadXRot() {
    return 40;
}

void Mob::beforeRemove() {}

bool Mob::canSpawn() {
    return level->getCubes(this, bb).empty() && !level->containsAnyLiquid(bb);
}

void Mob::outOfWorld() {
    int oldHealth = health;
    DamageSource source(DamageCause::Void);
    hurt(source, 4);
    if (health >= oldHealth) actuallyHurt(source, 4);
}

float Mob::getAttackAnim(float a) {
    float diff = attackAnim - oAttackAnim;
    if (diff < 0) diff += 1;
    return oAttackAnim + diff * a;
}

Vec3 Mob::getPos(float a) {
    if (a == 1) {
        return Vec3(x, y, z);
    }
    float x = xo + (this->x - xo) * a;
    float y = yo + (this->y - yo) * a;
    float z = zo + (this->z - zo) * a;

    return Vec3(x, y, z);
}

Vec3 Mob::getLookAngle() {
    return getViewVector(1);
}

Vec3 Mob::getViewVector(float a) {
    if (a == 1) {
        float yCos = (float)Mth::cos(-yRot * Mth::DEGRAD - Mth::PI);
        float ySin = (float)Mth::sin(-yRot * Mth::DEGRAD - Mth::PI);
        float xCos = (float)-Mth::cos(-xRot * Mth::DEGRAD);
        float xSin = (float)Mth::sin(-xRot * Mth::DEGRAD);

        return Vec3(ySin * xCos, xSin, yCos * xCos); // newTemp
    }
    float xRot = xRotO + (this->xRot - xRotO) * a;
    float yRot = yRotO + (this->yRot - yRotO) * a;

    float yCos = (float)Mth::cos(-yRot * Mth::DEGRAD - Mth::PI);
    float ySin = (float)Mth::sin(-yRot * Mth::DEGRAD - Mth::PI);
    float xCos = (float)-Mth::cos(-xRot * Mth::DEGRAD);
    float xSin = (float)Mth::sin(-xRot * Mth::DEGRAD);

    return Vec3(ySin * xCos, xSin, yCos * xCos); // newTemp
}

HitResult Mob::pick(float range, float a) {
    Vec3 from = getPos(a);
    return level->clip(from, from + getViewVector(a) * range);
}

bool Mob::interpolateOnly() {
    return level->isClientSide;
}

//ItemInstance getCarriedItem() {
//    return NULL;
//}

void Mob::handleEntityEvent(char id) {
    if (id == EntityEvent::HURT) {
        this->walkAnimSpeed = 1.5f;

        invulnerableTime = invulnerableDuration;
        hurtTime = hurtDuration = 10;
        hurtDir = 0;

        level->playSound(this, getHurtSound(), getSoundVolume(), getVoicePitch());
        hurt(DamageSource(DamageCause::Override), 0);
    } else if (id == EntityEvent::DEATH) {
        level->playSound(this, getDeathSound(), getSoundVolume(), getVoicePitch());
        health = 0;
        die(nullptr);
    } else {
        super::handleEntityEvent(id);
    }
}

SynchedEntityData* Mob::getEntityData() {
    return &entityData;
}

const SynchedEntityData* Mob::getEntityData() const {
    return &entityData;
}

MoveControl* Mob::getMoveControl() {
    return moveControl.get();
}

JumpControl* Mob::getJumpControl() {
    return jumpControl.get();
}

LookControl* Mob::getLookControl() {
    return lookControl.get();
}

PathNavigation* Mob::getNavigation() {
    return navigation.get();
}

Sensing* Mob::getSensing() {
    return sensing.get();
}

bool Mob::controlsBody() {
    return useNewAi() && !level->isClientSide;
}

Mob* Mob::getTarget() {
    return targetId != 0 ? level->getMob(targetId) : nullptr;
}

void Mob::setTarget(Mob* mob) {
    const int id = mob ? mob->entityId : 0;
    if (id != 0 && id != targetId) turnEasing.start();
    targetId = id;
}

Mob* Mob::getLastHurtByMob() {
    return lastHurtByMobId != 0 ? level->getMob(lastHurtByMobId) : nullptr;
}

void Mob::setLastHurtByMob(Mob* mob) {
    lastHurtByMobId = mob ? mob->entityId : 0;
    lastHurtByMobTime = tickCount;
}

void Mob::forgetLastHurtByMob() {
    if (lastHurtByMobId == 0) return;
    Mob* hurtBy = getLastHurtByMob();
    if (hurtBy == nullptr || !hurtBy->isAlive() || tickCount - lastHurtByMobTime > GrudgeTime)
        setLastHurtByMob(nullptr);
}

void Mob::setYya(float yya) {
    this->yya = yya;
}

float Mob::getSpeed() {
    return speed;
}

void Mob::setSpeed(float speed) {
    this->speed = speed;
    this->yya = speed;
}

void Mob::setJumping(bool jump) {
    jumping = jump;
}

bool Mob::useNewAi() {
    return false;
}

void Mob::checkDespawn() {
    checkDespawn(level->getNearestPlayer(this, -1));
}

void Mob::checkDespawn(Mob* nearestBlocking) {
    if (nearestBlocking != nullptr) {
        const bool removeIfFar = !persistent && removeWhenFarAway();
        float xd = nearestBlocking->x - x;
        float yd = nearestBlocking->y - y;
        float zd = nearestBlocking->z - z;
        float sd = xd * xd + yd * yd + zd * zd;

        if (removeIfFar && sd > 96 * 96) {
            //LOGI("removed some angry mob more than 10 meters away!\n");
            remove();
        }

        if (noActionTime > 30 * SharedConstants::TicksPerSecond && random.nextInt(800) == 0 && removeIfFar &&
            sd > 32 * 32)
            remove();
        else
            noActionTime = 0;
    }
}
bool Mob::isOnFire() {
    return super::isOnFire() || getSharedFlag(SharedFlagsInformation::FLAG_ONFIRE);
}

// Unlike Entity::setOnFire, water does not stop it
void Mob::setOnFire(int seconds) {
    onFire = Mth::Max(onFire, seconds * SharedConstants::TicksPerSecond);
}

bool Mob::getSharedFlag(int flag) {
    return entityData.getFlag<SharedFlagsInformation::SharedFlagsInformationType>(
        SharedFlagsInformation::DATA_SHARED_FLAGS_ID, flag
    );
}
void Mob::setSharedFlag(int flag, bool value) {
    if (value) {
        entityData.setFlag<SharedFlagsInformation::SharedFlagsInformationType>(
            SharedFlagsInformation::DATA_SHARED_FLAGS_ID, flag
        );
    } else {
        entityData.clearFlag<SharedFlagsInformation::SharedFlagsInformationType>(
            SharedFlagsInformation::DATA_SHARED_FLAGS_ID, flag
        );
    }
}

void Mob::updateAttackAnim() {
    if (swinging) {
        if (++swingTime >= SWING_DURATION) {
            swingTime = 0;
            swinging = false;
            //LOGI("Swinging! {}/{} ({:f})\n", swingTime, SWING_DURATION, attackAnim);
        }
    } else {
        swingTime = 0;
    }

    attackAnim = swingTime / (float)SWING_DURATION;
}

void Mob::swing() {
    if (!swinging || swingTime >= 3 || swingTime < 0) {
        swingTime = -1;
        swinging = true;
    }
}

bool Mob::isSneaking() {
    return getSharedFlag(SharedFlagsInformation::FLAG_SNEAKING);
}

bool Mob::isSleeping() {
    return false;
}

void Mob::setSneaking(bool value) {
    setSharedFlag(SharedFlagsInformation::FLAG_SNEAKING, value);
}

//
// Armor
//
int Mob::getDamageAfterArmorAbsorb(int damage) {
    int absorb = 25 - getArmorValue();
    int v = (damage)*absorb + dmgSpill;
    hurtArmor(damage);
    damage = v / 25;
    dmgSpill = v % 25;
    return damage;
}

ItemInstance* Mob::getArmor(int slot) {
    if (slot < 0 || slot >= NUM_ARMOR || armor[slot].isNull()) return nullptr;
    return &armor[slot];
}

void Mob::setArmor(int slot, const ItemInstance* item) {
    if (slot < 0 || slot >= NUM_ARMOR) return;
    if (item == nullptr)
        armor[slot].setNull();
    else
        armor[slot] = *item;
}

int Mob::getArmorValue() {
    int value = 0;
    for (int i = 0; i < NUM_ARMOR; i++)
        if (ItemInstance::isArmorItem(&armor[i])) value += ((ArmorItem*)armor[i].getItem())->defense;
    return value;
}

void Mob::hurtArmor(int damage) {
    damage = Mth::Max(1, damage / 4);
    for (int i = 0; i < NUM_ARMOR; i++) {
        ItemInstance& item = armor[i];
        if (!ItemInstance::isArmorItem(&item)) continue;
        item.hurtAndBreak(damage, this);
        if (item.count == 0) item.setNull();
    }
}

void Mob::drop(ItemInstance* item, bool randomly) {
    if (item == nullptr || item->isNull()) return;
    ItemEntity* thrown = new ItemEntity(level, x, y - 0.3f + getHeadHeight(), z, *item);
    delete item;
    thrown->throwTime = 2 * SharedConstants::TicksPerSecond;

    const float dir = random.nextFloat() * Mth::PI * 2;
    if (randomly) {
        const float speed = random.nextFloat() * 0.5f;
        thrown->xd = -Mth::sin(dir) * speed;
        thrown->yd = 0.2f;
        thrown->zd = Mth::cos(dir) * speed;
    } else {
        const float speed = 0.3f;
        const float spread = random.nextFloat() * 0.02f;
        const Vec3 look = getLookAngle();
        thrown->xd = look.x * speed + Mth::cos(dir) * spread;
        thrown->yd = look.y * speed + 0.1f + (random.nextFloat() - random.nextFloat()) * 0.1f;
        thrown->zd = look.z * speed + Mth::sin(dir) * spread;
    }
    level->addEntity(thrown);
}
