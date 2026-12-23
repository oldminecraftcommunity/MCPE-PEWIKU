#ifndef NET_MINECRAFT_WORLD_ENTITY__Mob_H__
#define NET_MINECRAFT_WORLD_ENTITY__Mob_H__

//package net.minecraft.world.entity;

#include <memory>
#include <string>
#include "Entity.h"
#include "EntityTypes.h"
#include "SynchedEntityData.h"
#include "MobAttributes.h"
#include "MovementBuffer.h"
#include "ai/control/TurnEasing.h"

class CompoundTag;

class Level;
class CompundTag;

class MoveControl;
class JumpControl;
class LookControl;
class BodyControl;
class PathNavigation;
class GoalSelector;
class Sensing;

class Mob : public Entity
{
    using super = Entity;

public:
    static constexpr int ATTACK_DURATION = 5;
    static constexpr int SWING_DURATION = 6;

    Mob(Level* level);
    ~Mob() override;

    void _init();
    void reset() override;

    void moveTo(float x, float y, float z, float yRot, float xRot) override;

    virtual void knockback(Entity* source, int dmg, float xd, float zd);
    virtual void die(Entity* source);

    virtual bool canSee(Entity* target);

    virtual bool onLadder();

    virtual void spawnAnim();
    virtual std::string getTexture();

    bool isAlive() override;
    bool isPickable() override;
    bool isPushable() override;
    bool isShootable() override;

    using Entity::push;
    void push(Entity* e) override;

    MoveControl* getMoveControl();
    JumpControl* getJumpControl();
    LookControl* getLookControl();
    PathNavigation* getNavigation();
    Sensing* getSensing();
    const TurnEasing& getTurnEasing() const { return turnEasing; }
    // Head and body turn apart, as goals and BodyControl turn them
    bool controlsBody();

    // What the mob goes for, and who hurt it last
    virtual Mob* getTarget();
    virtual void setTarget(Mob* mob);
    Mob* getLastHurtByMob();
    void setLastHurtByMob(Mob* mob);
    virtual bool canAttack(Mob* target) { return true; }
    virtual bool doHurtTarget(Entity* target) { return false; }

    // Once a new mob is in the level: what it is born with, such as a baby or a jockey
    virtual void finalizeMobSpawn() {}
    // Kept when players are far away, as one from a spawn egg or with loot
    void setPersistent();
    bool isPersistent() const { return persistent; }
    virtual int getMaxHeadXRot();

    virtual bool isSleeping();
    virtual bool isWaterMob();

    bool isSneaking() override;
    virtual void setSneaking(bool value);

    float getHeadHeight() override;

    virtual float getVoicePitch();

    virtual void playAmbientSound();
    virtual int getAmbientSoundInterval();
    virtual int getItemInHandIcon(ItemInstance* item, int layer) { return item->getIcon(); }
    void lerpTo(float x, float y, float z, float yRot, float xRot, int steps) override;
    // False for the player of a guest on the host: the guest moves it and sends where it is
    virtual bool isMovedHere() const { return true; }

    void setYya(float yya);
    float getSpeed();
    void setSpeed(float speed);
    void setJumping(bool jump);
    float getMovementSpeed() const { return attributes.movementSpeed.getValue(); }
    float getFollowRange() const { return attributes.followRange.getValue(); }

    void tick() override;
    void baseTick() override;
    virtual void superTick();
    void rideTick() override;

    virtual void heal(int heal);
    virtual int getMaxHealth() { return 10; }
    bool hurt(const DamageSource& source, int dmg) override;
    virtual void actuallyHurt(const DamageSource& source, int dmg);
    void animateHurt() override;
    virtual int getArmorValue();

    static constexpr int NUM_ARMOR = 4;
    // The armour in a slot of ArmorItem, NULL when there is none
    ItemInstance* getArmor(int slot);
    void setArmor(int slot, const ItemInstance* item);
    // Wears down each piece of armour by a quarter of the damage
    virtual void hurtArmor(int damage);

    bool isOnFire() override;
    void setOnFire(int seconds) override;

    virtual HitResult pick(float range, float a);

    virtual void travel(float xa, float ya);
    virtual void updateWalkAnim();

    virtual void aiStep();

    SynchedEntityData* getEntityData() override;
    const SynchedEntityData* getEntityData() const override;

    void addAdditonalSaveData(CompoundTag& entityTag) override;
    void readAdditionalSaveData(const CompoundTag& tag) override;

    virtual void beforeRemove();

    virtual bool canSpawn();
    // Counted against the surface spawn cap rather than the underground one
    virtual bool isSurfaceMob() { return true; }
    // Whether the spawner's despawn check removes this mob now
    virtual bool shouldDespawn() { return false; }

    virtual float getAttackAnim(float a);

    virtual Vec3 getPos(float a);
    virtual Vec3 getLookAngle();
    virtual Vec3 getViewVector(float a);

    bool isMob() override { return true; }
    virtual bool isBaby() { return false; }

    void handleEntityEvent(char id) override;
    virtual ItemInstance* getCarriedItem() { return nullptr; }
    virtual int getUseItemDuration() { return 0; }
    virtual void swing();

    // Throws an item from the head, ahead or to a random side, and takes it over
    virtual void drop(ItemInstance* item, bool randomly);

protected:
    void causeFallDamage(float distance) override;

    void outOfWorld() override;
    virtual bool removeWhenFarAway();

    virtual int getDeathLoot();
    virtual void dropDeathLoot();
    virtual bool givesLoot() { return !isBaby(); }

    virtual bool isImmobile();

    virtual void jumpFromGround();

    virtual void updateAi();
    virtual void newServerAiStep();

    void setSize(float w, float h) override;
    // For a mob half as big while a baby; the size then follows isBaby(), on guests too
    void setAdultSize(float w, float h);
    void updateBabySize();

    virtual float getSoundVolume();
    virtual const char* getAmbientSound();
    virtual std::string getHurtSound();
    virtual std::string getDeathSound();

    virtual float getWalkingSpeedModifier();

    virtual int getDamageAfterArmorAbsorb(int damage);

    bool interpolateOnly();
    virtual bool useNewAi();
    bool getSharedFlag(int flag);
    void setSharedFlag(int flag, bool value);
    void checkDespawn(Mob* nearestBlocking);
    void checkDespawn();
    void updateAttackAnim();
    // A player did so in the last 5 seconds
    bool wasHurtByPlayer() const { return hurtByPlayerTime > 0; }
    // Turns the head and the body to where the mob faces
    void alignToRotation();

public:
    int invulnerableDuration = 20;

    float timeOffs;

    float rotA;
    float yBodyRot, yBodyRotO;
    float yHeadRot, yHeadRotO;
    //bool interpolateOnly;

    float oAttackAnim = 0, attackAnim = 0;

    int health;
    int lastHealth;

    int hurtTime;
    int hurtDuration;
    float hurtDir;

    int deathTime;
    int attackTime;
    float oTilt, tilt;

    float fallTime;

    float walkAnimSpeedO = 0;
    float walkAnimSpeed = 0;
    float walkAnimPos = 0;

    Vec3 aimDirection;
    int arrowCount = 0;
    int removeArrowTime = 0;

    Random random;

protected:
    SynchedEntityData entityData;
    ItemInstance armor[NUM_ARMOR];
    bool swinging = false;
    int swingTime = 0;
    int noActionTime;
    float xxa, yya, yRotA;

    float walkingSpeed = 0.1f;
    float flyingSpeed = 0.02f;
    MobAttributes attributes;
    // How far the legs go with a step
    float walkAnimFactor = 1;

    std::string textureName;
    std::string modelName;
    int deathScore = 0;
    float rotOffs;
    float bobStrength = 1;
    float renderOffset = 0;

    // Catches up with a place over `steps` ticks; for an entity moved here
    void lerpSteps(float x, float y, float z, float yRot, float xRot, int steps);

    int lSteps = 0;
    float lx = 0, ly = 0, lz = 0, lyr = 0, lxr = 0;
    MovementBuffer movement;
    int lastHurt = 0;
    int dmgSpill = 0;

    // A turn under MinSentTurn degrees is not sent; a speed change over MinSentKnock, such as a hit, is sent at once
    static constexpr float MinSentTurn = 4;
    static constexpr float MinSentKnock = .1f;
    static constexpr float NearPlayerDistance = 32;
    int getSendInterval();

    float sentX = 0, sentY = 0, sentZ = 0, sentRotX = 0, sentRotY = 0;
    float sentXd = 0, sentYd = 0, sentZd = 0;
    int sentPosAge, sentMotionAge;

    //bool hasHair;
    bool allowAlpha = true;
    bool jumping = false;
    bool autoSendPosRot = true;

    std::unique_ptr<MoveControl> moveControl;
    std::unique_ptr<JumpControl> jumpControl;
    std::unique_ptr<LookControl> lookControl;
    std::unique_ptr<BodyControl> bodyControl;
    std::unique_ptr<PathNavigation> navigation;
    std::unique_ptr<Sensing> sensing;
    TurnEasing turnEasing;
    std::unique_ptr<GoalSelector> goalSelector;
    std::unique_ptr<GoalSelector> targetSelector;

private:
    void updateBodyRot();
    void turnWithMount(const Mob& mount);
    float getFriction();
    void forgetLastHurtByMob();
    void rememberAttacker(const DamageSource& source);
    bool isBlowOfPlayer(const DamageSource& source);
    void pushFrom(Entity* source, int dmg);
    // Fire goes over from a burning attacker or its projectile
    void catchFireFrom(const DamageSource& source);
    void pushEntities();

    float adultWidth = 0, adultHeight = 0;
    bool sizedAsBaby = false;
    bool persistent = false;

    int ambientSoundTime;
    int noJumpDelay = 0;

    float speed = 0;
    int targetId = 0;
    int lastHurtByMobId = 0;
    int lastHurtByMobTime = 0;
    int hurtByPlayerTime = 0;
    // Until a blow of a player can push again
    int playerPushTime = 0;
};

#endif /*NET_MINECRAFT_WORLD_ENTITY__Mob_H__*/
