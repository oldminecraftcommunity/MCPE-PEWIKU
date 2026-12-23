#ifndef NET_MINECRAFT_WORLD_ENTITY__Entity_H__
#define NET_MINECRAFT_WORLD_ENTITY__Entity_H__

//package net.minecraft.world.entity;

class Level;
class Player;
class EntityPos;
class Material;
class ItemEntity;
class ItemInstance;
class CompoundTag;

#include "DamageSource.h"
#include "EntityRendererId.h"
#include "../level/CellLight.h"
#include "../phys/AABB.h"
#include "../../SharedConstants.h"
//#include "../../util/MemUtils.h"
#include "../../util/Mth.h"
#include "../../util/Random.h"

class SynchedEntityData;

class Entity
{
public:
    static int entityCounter;
    static constexpr int TOTAL_AIR_SUPPLY = 15 * SharedConstants::TicksPerSecond;

    Entity(Level* level);
    virtual ~Entity();

    void _init();
    virtual void reset(); // { super::reset(); _init(); }

    int hashCode();
    bool operator==(Entity& rhs);

    virtual void setLevel(Level* level);

    virtual void remove();

    virtual void setPos(float x, float y, float z);
    virtual void move(float xa, float ya, float za);
    // The tiles that the entity touches act on it
    void checkTileCollisions();
    virtual void moveTo(float x, float y, float z, float yRot, float xRot);
    virtual void moveRelative(float xa, float za, float speed);

    virtual void lerpTo(float x, float y, float z, float yRot, float xRot, int steps);
    virtual void lerpMotion(float xd, float yd, float zd);

    virtual void turn(float xo, float yo);
    virtual void interpolateTurn(float xo, float yo);

    virtual void tick();
    virtual void baseTick();

    virtual bool intersects(float x0, float y0, float z0, float x1, float y1, float z1);
    virtual bool isFree(float xa, float ya, float za, float grow);
    virtual bool isFree(float xa, float ya, float za);
    virtual bool isInWall();
    bool isInWater() const;
    bool isInWaterOrRain();
    virtual bool isInLava();
    virtual bool isUnderLiquid(const Material* material);

    virtual void makeStuckInWeb();

    virtual float getHeadHeight();
    virtual float getShadowHeightOffs();

    // The cell whose light the entity is in. False: its chunks are not there
    virtual bool findLightCell(int& x, int& y, int& z);
    // For what the entity does. Drawing takes getLight
    float getBrightness(float a);
    // Between the cells above each other, so that a swimmer does not flicker
    virtual CellLight getLight();

    float distanceTo(Entity* e);
    float distanceTo(float x2, float y2, float z2);
    float distanceToSqr(float x2, float y2, float z2);
    float distanceToSqr(Entity* e);

    virtual bool interactPreventDefault();
    virtual bool interact(Player* player);
    virtual void playerTouch(Player* player);

    virtual void push(Entity* e);
    virtual void push(float xa, float ya, float za);
    // On the host: a hit or an explosion changed the motion
    virtual void onPushed() {}

    // A rider is ticked and placed by its mount
    bool isRiding() const { return riding != nullptr; }
    Entity* getRiding() const { return riding; }
    Entity* getRider() const { return rider; }
    // Not onto a mount that carries another rider
    void startRiding(Entity& mount);
    void stopRiding();
    virtual void rideTick();
    virtual void positionRider(Entity& rider);
    // The seat of a mount above its feet, and how far a rider sits above a seat
    virtual float getRideHeight();
    virtual float getRidingHeight();

    virtual bool isPickable();
    virtual bool isPushable();
    virtual bool isShootable();

    virtual bool isSneaking();

    virtual bool isAlive();
    virtual bool isOnFire();

    virtual bool isPlayer();
    virtual bool isCreativeModeAllowed();

    virtual bool shouldRender(Vec3& c);
    virtual bool shouldRenderAtSqrDistance(float distance);

    virtual bool hurt(const DamageSource& source, int damage);
    virtual void animateHurt();

    virtual void handleEntityEvent(char eventId) {}

    virtual float getPickRadius();

    virtual ItemEntity* spawnAtLocation(int resource, int count);
    virtual ItemEntity* spawnAtLocation(int resource, int count, float yOffs);
    // @attn: right now this means a pointer that spawnAtLocation takes ownership of
    virtual ItemEntity* spawnAtLocation(ItemInstance* itemInstance, float yOffs);

    virtual void awardKillScore(Entity* victim, int score);

    virtual void setEquippedSlot(int slot, int item, int auxValue);

    virtual bool save(CompoundTag& entityTag);
    // Saves the entity even while it carries a rider
    bool saveAsMount(CompoundTag& entityTag);
    virtual void saveWithoutId(CompoundTag& entityTag);
    virtual void load(const CompoundTag& entityTag);
    virtual SynchedEntityData* getEntityData();
    virtual const SynchedEntityData* getEntityData() const;

    __inline bool isEntityType(int type) { return getEntityTypeId() == type; }
    virtual int getEntityTypeId() const = 0;
    virtual int getCreatureBaseType() const { return 0; }
    virtual EntityRendererId queryEntityRenderer() { return ER_DEFAULT_RENDERER; }

    virtual bool isMob() { return false; }
    // I hate myself
    virtual bool isItemEntity();
    // Me 2
    virtual bool isHangingEntity();

    virtual int getAuxData();
    // The entity that shot, threw or lit this one, 0 if none
    virtual int getOwnerId() const { return 0; }

    Vec3 getRandomPointInAABB(Random& random);

protected:
    virtual void setRot(float yRot, float xRot);
    virtual void setSize(float w, float h);
    virtual void setPos(EntityPos* pos);
    // Lifts the entity out of blocks and stops it; clearMore (a respawn) also levels its look
    virtual void resetPos(bool clearMore);
    virtual void outOfWorld();

    // What of the entity water can reach
    virtual AABB getWaterBox();
    // Once a tick, as every call adds the push of a current
    void updateWaterState();

    virtual void checkFallDamage(float ya, bool onGround);
    virtual void causeFallDamage(float fallDamage2);
    virtual void markHurt();

    virtual void burn(int dmg);
    virtual void lavaHurt();
    virtual void setOnFire(int seconds);

    virtual void readAdditionalSaveData(const CompoundTag& tag) = 0;
    virtual void addAdditonalSaveData(CompoundTag& tag) = 0;

    virtual void playStepSound(int xt, int yt, int zt, int t);

public:
    float x = 0, y = 0, z = 0;

    int xChunk = 0, yChunk = 0, zChunk = 0;

    int entityId;

    float viewScale = 1.0f;

    Level* level;
    float xo = 0, yo = 0, zo = 0;
    float xd = 0, yd = 0, zd = 0;
    float yRot = 0, xRot = 0;
    float yRotO = 0, xRotO = 0;

    AABB bb;

    float heightOffset = 0;

    float bbWidth = 0.6f;
    float bbHeight = 1.8f;

    float walkDistO = 0;
    float walkDist = 0;

    float xOld = 0, yOld = 0, zOld = 0;
    float ySlideOffset = 0;
    float footSize = 0;
    float pushthrough = 0;

    int tickCount = 0;
    int invulnerableTime = 0;
    int airSupply = TOTAL_AIR_SUPPLY;
    int onFire = 0;
    int flameTime = 1;

    EntityRendererId entityRendererId = ER_DEFAULT_RENDERER;

    //Ref<Entity>* ref;

    //   bool hovered = false;

    //   std::string customTextureUrl;
    //   std::string customTextureUrl2;
    //   /*protected*/ bool fireImmune = false;

    float fallDistance = 0;
    bool blocksBuilding = false;
    bool inChunk = false;

    bool onGround = false;
    bool horizontalCollision = false, verticalCollision = false;
    bool collision = false;
    bool hurtMarked = false;

    bool slide = true;
    bool removed = false;
    bool noPhysics = false;
    bool canRemove = true; //@todo: remove
    bool invisible = false;
    bool reallyRemoveIfPlayer = false;

protected:
    static Random sharedRandom;
    int airCapacity = TOTAL_AIR_SUPPLY;
    bool makeStepSound = true;
    bool inWater = false;
    bool fireImmune = false;

protected:
    bool firstTick = true;
    int nextStep = 1;
    static constexpr int DATA_AIR_SUPPLY_ID = 1;
    bool isStuckInWeb = false;

private:
    void stepOff(const Entity& mount);
    float getLightHeight() const;
    void splash();
    void landOnTile();
    void addLandingDust(int tileId, int data);

    Entity* riding = nullptr;
    Entity* rider = nullptr;
};

#endif /*NET_MINECRAFT_WORLD_ENTITY__Entity_H__*/
