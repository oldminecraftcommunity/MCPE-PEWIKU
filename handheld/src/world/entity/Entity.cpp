#include "Entity.h"

#include <cmath>

#include "EntityPos.h"
#include "../level/Level.h"
#include "../level/material/Material.h"
#include "../level/tile/LiquidTile.h"
#include "item/ItemEntity.h"
#include "../item/ItemInstance.h"
#include "../../nbt/Tag.h"
#include "../../util/PerfTimer.h"

// How far from its mount a rider gets off, and how many tiles up it may look for room
constexpr float StepOffDistance = 1.6f;
constexpr int StepOffHeight = 2;
// Of the box: a tile that only borders on it is not touched
constexpr float TouchDepth = 0.001f;

int Entity::entityCounter = 0;
Random Entity::sharedRandom(static_cast<int>(getEpochTimeS()));

Entity::Entity(Level* level) : level(level), bb(0, 0, 0, 0, 0, 0) {
    _init();

    entityId = ++entityCounter;

    //ref = Ref<Entity>::create(this);

    setPos(0, 0, 0);
}

Entity::~Entity() {
    //if (ref->isUnique())
    //  delete ref;
}

SynchedEntityData* Entity::getEntityData() {
    return nullptr;
}
const SynchedEntityData* Entity::getEntityData() const {
    return nullptr;
}

bool Entity::isInWall() {
    int xt = Mth::floor(x);
    int yt = Mth::floor(y + getHeadHeight());
    int zt = Mth::floor(z);
    return level->isSolidBlockingTile(xt, yt, zt);
}

void Entity::resetPos(bool clearMore) {
    if (level == nullptr) return;
    while (y > 0) {
        setPos(x, y, z);
        if (level->getCubes(this, bb).size() == 0) break;
        y += 1;
    }

    xd = yd = zd = 0;
    if (clearMore) xRot = 0;
}

bool Entity::isInWater() const {
    return inWater;
}

/*virtual*/
AABB Entity::getWaterBox() {
    // Cutting 0.4 off both ends would leave nothing of a low box
    const float cut = bb.y1 - bb.y0 > 0.8f ? 0.4f : 0.1f;
    return bb.grow(0, -cut, 0);
}

void Entity::updateWaterState() {
    const bool wasInWater = inWater;
    inWater = level->checkAndHandleWater(getWaterBox(), Material::water, this);
    if (!inWater) return;

    if (!wasInWater && !firstTick) splash();
    fallDistance = 0;
    onFire = 0;
}

void Entity::splash() {
    float speed = sqrt(xd * xd * 0.2f + yd * yd + zd * zd * 0.2f) * 0.2f;
    if (speed > 1) speed = 1;
    level->playSound(this, "random.splash", speed, 1 + (sharedRandom.nextFloat() - sharedRandom.nextFloat()) * 0.4f);
    float yt = floorf(bb.y0);
    for (int i = 0; i < 1 + bbWidth * 20; i++) {
        float xo = (sharedRandom.nextFloat() * 2 - 1) * bbWidth;
        float zo = (sharedRandom.nextFloat() * 2 - 1) * bbWidth;
        level->addParticle(PARTICLETYPE(bubble), x + xo, yt + 1, z + zo, xd, yd - sharedRandom.nextFloat() * 0.2f, zd);
    }
    for (int i = 0; i < 1 + bbWidth * 20; i++) {
        float xo = (sharedRandom.nextFloat() * 2 - 1) * bbWidth;
        float zo = (sharedRandom.nextFloat() * 2 - 1) * bbWidth;
        level->addParticle(PARTICLETYPE(splash), x + xo, yt + 1, z + zo, xd, yd - sharedRandom.nextFloat() * 0.2f, zd);
    }
}

bool Entity::isInWaterOrRain() {
    // Rain in 0.12: || Weather::isRainingAt(TilePos(x, y + bbHeight, z))
    return inWater;
}

bool Entity::isInLava() {
    return level->containsMaterial(bb.grow(-0.1f, -0.4f, -0.1f), Material::lava);
}

bool Entity::isFree(float xa, float ya, float za, float grow) {
    AABB box = bb.grow(grow, grow, grow).cloneMove(xa, ya, za);
    const std::vector<AABB>& aABBs = level->getCubes(this, box);
    if (aABBs.size() > 0) return false;
    if (level->containsAnyLiquid(box)) return false;
    return true;
}

bool Entity::isFree(float xa, float ya, float za) {
    AABB box = bb.cloneMove(xa, ya, za);
    const std::vector<AABB>& aABBs = level->getCubes(this, box);
    if (aABBs.size() > 0) return false;
    if (level->containsAnyLiquid(box)) return false;
    return true;
}

//static void __attribute__((noinline)) setPositionFromBbox(Entity* e) { // @RPI
//    const AABB& bb = e->bb;
//    e->x = (e->bb.x0 + e->bb.x1) / 2.0f;
//    e->y = bb.y0 + e->heightOffset - e->ySlideOffset;
//    e->z = (bb.z0 + bb.z1) / 2.0f;
//}

/*public*/
void Entity::move(float xa, float ya, float za) {
    //if (std::abs(xa) + std::abs(ya) + std::abs(za) < 0.00001f) //@RPI
    //  return;

    if (noPhysics) {
        bb.move(xa, ya, za);
        x = (bb.x0 + bb.x1) / 2.0f;
        y = bb.y0 + heightOffset - ySlideOffset;
        z = (bb.z0 + bb.z1) / 2.0f;
        return;
    }

    TIMER_PUSH("move");

    float xo = x;
    float zo = z;

    if (isStuckInWeb) {
        isStuckInWeb = false;

        xa *= .25f;
        ya *= .05f;
        za *= .25f;
        xd = .0f;
        yd = .0f;
        zd = .0f;
    }

    float xaOrg = xa;
    float yaOrg = ya;
    float zaOrg = za;

    AABB bbOrg = bb;

    bool sneaking = onGround && isSneaking();

    if (sneaking) {
        float d = 0.05f;
        while (xa != 0 && level->getCubes(this, bb.cloneMove(xa, -1.0, 0)).empty()) {
            if (xa < d && xa >= -d)
                xa = 0;
            else if (xa > 0)
                xa -= d;
            else
                xa += d;
            xaOrg = xa;
        }
        while (za != 0 && level->getCubes(this, bb.cloneMove(0, -1.0, za)).empty()) {
            if (za < d && za >= -d)
                za = 0;
            else if (za > 0)
                za -= d;
            else
                za += d;
            zaOrg = za;
        }

        while (xa != 0 && za != 0 && level->getCubes(this, bb.cloneMove(xa, -1.0, za)).empty()) {
            if (xa < d && xa >= -d)
                xa = 0;
            else if (xa > 0)
                xa -= d;
            else
                xa += d;
            if (za < d && za >= -d)
                za = 0;
            else if (za > 0)
                za -= d;
            else
                za += d;
            xaOrg = xa;
            zaOrg = za;
        }
    }

    std::vector<AABB>& aABBs = level->getCubes(this, bb.expand(xa, ya, za));

    // LAND FIRST, then x and z
    for (unsigned int i = 0; i < aABBs.size(); i++)
        ya = aABBs[i].clipYCollide(bb, ya);
    bb.move(0, ya, 0);

    if (!slide && yaOrg != ya) {
        xa = ya = za = 0;
    }

    bool og = onGround || (yaOrg != ya && yaOrg < 0);

    for (unsigned int i = 0; i < aABBs.size(); i++)
        xa = aABBs[i].clipXCollide(bb, xa);

    bb.move(xa, 0, 0);

    if (!slide && xaOrg != xa) {
        xa = ya = za = 0;
    }

    for (unsigned int i = 0; i < aABBs.size(); i++)
        za = aABBs[i].clipZCollide(bb, za);
    bb.move(0, 0, za);

    if (!slide && zaOrg != za) {
        xa = ya = za = 0;
    }

    if (footSize > 0 && og && (ySlideOffset < 0.05f) && ((xaOrg != xa) || (zaOrg != za))) {

        float xaN = xa;
        float yaN = ya;
        float zaN = za;

        xa = xaOrg;
        ya = footSize;
        za = zaOrg;

        AABB normal = bb;
        bb.set(bbOrg);
        aABBs = level->getCubes(this, bb.expand(xa, ya, za));

        // LAND FIRST, then x and z
        for (unsigned int i = 0; i < aABBs.size(); i++)
            ya = aABBs[i].clipYCollide(bb, ya);
        bb.move(0, ya, 0);

        if (!slide && yaOrg != ya) {
            xa = ya = za = 0;
        }

        for (unsigned int i = 0; i < aABBs.size(); i++)
            xa = aABBs[i].clipXCollide(bb, xa);
        bb.move(xa, 0, 0);

        if (!slide && xaOrg != xa) {
            xa = ya = za = 0;
        }

        for (unsigned int i = 0; i < aABBs.size(); i++)
            za = aABBs[i].clipZCollide(bb, za);
        bb.move(0, 0, za);

        if (!slide && zaOrg != za) {
            xa = ya = za = 0;
        }

        if (xaN * xaN + zaN * zaN >= xa * xa + za * za) {
            xa = xaN;
            ya = yaN;
            za = zaN;
            bb.set(normal);
        } else {
            ySlideOffset += 0.5f;
        }
    }

    TIMER_POP_PUSH("rest");

    x = (bb.x0 + bb.x1) / 2.0f;
    y = bb.y0 + heightOffset - ySlideOffset;
    z = (bb.z0 + bb.z1) / 2.0f;

    horizontalCollision = (xaOrg != xa) || (zaOrg != za);
    verticalCollision = (yaOrg != ya);
    onGround = yaOrg != ya && yaOrg < 0;
    collision = horizontalCollision || verticalCollision;
    checkFallDamage(ya, onGround);

    if (xaOrg != xa) xd = 0;
    if (yaOrg != ya) yd = 0;
    if (zaOrg != za) zd = 0;

    float xm = x - xo;
    float zm = z - zo;

    if (makeStepSound && !sneaking) {
        walkDist += Mth::sqrt(xm * xm + zm * zm) * 0.6f;
        int xt = Mth::floor(x);
        int yt = Mth::floor(y - 0.2f - this->heightOffset);
        int zt = Mth::floor(z);

        int t = level->getTile(xt, yt, zt);
        if (t == 0) {
            int under = level->getTile(xt, yt - 1, zt);
            if (Tile::fence->id == under || Tile::fenceGate->id == under) {
                t = under;
            }
        }

        if (walkDist > nextStep && t > 0) {
            nextStep = ((int)walkDist) + 1;
            playStepSound(xt, yt, zt, t);
            //Tile::tiles[t]->stepOn(level, xt, yt, zt, this); //@todo: step
        }
    }

    ySlideOffset *= 0.4f;
    checkTileCollisions();

    TIMER_POP();
}

void Entity::checkTileCollisions() {
    const AABB box = bb.grow(-TouchDepth, -TouchDepth, -TouchDepth);
    int x0 = Mth::floor(box.x0);
    int y0 = Mth::floor(box.y0);
    int z0 = Mth::floor(box.z0);
    int x1 = Mth::floor(box.x1);
    int y1 = Mth::floor(box.y1);
    int z1 = Mth::floor(box.z1);

    if (level->hasChunksAt(x0, y0, z0, x1, y1, z1)) {
        for (int x = x0; x <= x1; x++)
            for (int y = y0; y <= y1; y++)
                for (int z = z0; z <= z1; z++) {
                    int t = level->getTile(x, y, z);
                    if (t > 0) {
                        Tile::tiles[t]->entityInside(level, x, y, z, this);
                    }
                }
    }
}

void Entity::makeStuckInWeb() {
    isStuckInWeb = true;
    fallDistance = 0;
}

/*public virtual*/
bool Entity::isUnderLiquid(const Material* material) {
    float yp = y + getHeadHeight();
    int xt = Mth::floor(x);
    int yt = Mth::floor((float)Mth::floor(yp));
    int zt = Mth::floor(z);
    int t = level->getTile(xt, yt, zt);
    if (t != 0 && Tile::tiles[t]->material == material) {
        float hh = LiquidTile::getHeight(level->getData(xt, yt, zt)) - 1 / 9.0f;
        float h = yt + 1 - hh;
        return yp < h;
    }
    return false;
}

/*protected virtual*/
void Entity::setPos(EntityPos* pos) {
    if (pos->move)
        setPos(pos->x, pos->y, pos->z);
    else
        setPos(x, y, z);

    if (pos->rot)
        setRot(pos->yRot, pos->xRot);
    else
        setRot(yRot, xRot);
}

void Entity::setPos(float x, float y, float z) {
    this->x = x;
    this->y = y;
    this->z = z;
    float w = bbWidth / 2;
    float h = bbHeight;
    bb.set(x - w, y - heightOffset + ySlideOffset, z - w, x + w, y - heightOffset + ySlideOffset + h, z + w);
}

/*virtual*/
bool Entity::findLightCell(int& xTile, int& yTile, int& zTile) {
    xTile = Mth::floor(x);
    yTile = Mth::floor(getLightHeight());
    zTile = Mth::floor(z);
    return level->hasChunksAt(
        Mth::floor(bb.x0), Mth::floor(bb.y0), Mth::floor(bb.z0), Mth::floor(bb.x1), Mth::floor(bb.y1), Mth::floor(bb.z1)
    );
}

float Entity::getBrightness(float a) {
    int xTile, yTile, zTile;
    return findLightCell(xTile, yTile, zTile) ? level->getBrightness(xTile, yTile, zTile) : 0;
}

float Entity::getLightHeight() const {
    return y - heightOffset + (bb.y1 - bb.y0) * 0.66f;
}

// What lies on ice or TNT is lit from above, not from the dark inside of the block
static bool isFullBlock(Level* level, int x, int y, int z) {
    Tile* tile = Tile::tiles[level->getTile(x, y, z)];
    return tile != nullptr && tile->material->blocksMotion() && tile->isCubeShaped();
}

/*virtual*/
CellLight Entity::getLight() {
    int xTile, yTile, zTile;
    if (!findLightCell(xTile, yTile, zTile)) return CellLight();

    // The light of a cell is that of its middle; between two middles it changes evenly
    const float height = getLightHeight() - 0.5f;
    const int below = Mth::floor(height);
    if (isFullBlock(level, xTile, below, zTile)) return level->getLight(xTile, below + 1, zTile);
    if (isFullBlock(level, xTile, below + 1, zTile)) return level->getLight(xTile, below, zTile);
    const float share = height - below;
    return level->getLight(xTile, below, zTile) * (1 - share) + level->getLight(xTile, below + 1, zTile) * share;
}

bool Entity::operator==(Entity& rhs) {
    return entityId == rhs.entityId;
}

int Entity::hashCode() {
    return entityId;
}

void Entity::remove() {
    removed = true;
}

void Entity::setSize(float w, float h) {
    if (w == bbWidth && h == bbHeight) return;
    const float oldWidth = bbWidth;
    bbWidth = w;
    bbHeight = h;
    const float inset = Mth::Max((oldWidth - w) / 2, 0.0f);
    bb.set(bb.x0 + inset, bb.y0, bb.z0 + inset, bb.x0 + inset + w, bb.y0 + h, bb.z0 + inset + w);

    // Growing beside a wall must not leave the entity inside it
    if (w > oldWidth && !firstTick && !level->isClientSide) move(oldWidth - w, 0, oldWidth - w);
}

void Entity::setRot(float yRot, float xRot) {
    this->yRot = yRotO = yRot;
    this->xRot = xRotO = xRot;
}

void Entity::turn(float xo, float yo) {
    float xRotOld = xRot;
    float yRotOld = yRot;

    yRot += xo * 0.15f;
    xRot -= yo * 0.15f;
    if (xRot < -90) xRot = -90;
    if (xRot > 90) xRot = 90;

    xRotO += xRot - xRotOld;
    yRotO += yRot - yRotOld;
}

void Entity::interpolateTurn(float xo, float yo) {
    yRot += xo * 0.15f;
    xRot -= yo * 0.15f;
    if (xRot < -90) xRot = -90;
    if (xRot > 90) xRot = 90;
}

void Entity::tick() {
    baseTick();
}

void Entity::baseTick() {
    TIMER_PUSH("entityBaseTick");

    tickCount++;
    walkDistO = walkDist;
    xo = x;
    yo = y;
    zo = z;
    xRotO = xRot;
    yRotO = yRot;

    updateWaterState();

    if (!fireImmune) {
        const bool wet = isInWaterOrRain();
        if (level->containsFireTile(bb)) {
            burn(1);
            if (!wet && ++onFire == 0) setOnFire(15);
        } else if (onFire <= 0) {
            onFire = -flameTime;
        }

        if (wet && isOnFire() && !isInLava()) {
            //level->playSound(this, "random.fizz", 0.7f, 1.6f + (sharedRandom.nextFloat() - sharedRandom.nextFloat()) * 0.4f);
            onFire = -flameTime;
            for (int i = 0; i < 5; i++) {
                Vec3 p = getRandomPointInAABB(level->random);
                level->addParticle(PARTICLETYPE(explode), p.x, p.y, p.z, 0, 0, 0);
            }
        }
    }

    if (level->isClientSide) {
        onFire = 0;
    } else if (onFire > 0) {
        if (fireImmune) {
            onFire = Mth::Max(onFire - 4, 0);
        } else {
            if (onFire % 20 == 0) {
                hurt(DamageSource(DamageCause::FireTick), 1);
            }
            onFire--;
        }
    }

    if (isInLava()) {
        lavaHurt();
        fallDistance *= 0.5f;
    }

    if (y < -64) {
        outOfWorld();
    }

    firstTick = false;
    TIMER_POP();
}

void Entity::outOfWorld() {
    remove();
}

void Entity::checkFallDamage(float ya, bool onGround) {
    // Shallow water breaks a fall before the next tick
    if (!isInWater()) updateWaterState();

    if (!onGround) {
        if (ya < 0) fallDistance -= ya;
        return;
    }
    if (fallDistance <= 0) return;
    if (isMob()) landOnTile();
    causeFallDamage(fallDistance);
    fallDistance = 0;
}

void Entity::landOnTile() {
    const int xt = Mth::floor(x);
    int yt = Mth::floor(y - 0.2f - heightOffset);
    const int zt = Mth::floor(z);
    int t = level->getTile(xt, yt, zt);
    int dustY = yt;
    if (t == 0 && level->getTile(xt, yt - 1, zt) == Tile::fence->id) {
        t = Tile::fence->id;
        dustY = yt - 1;
    }
    if (t <= 0) return;

    Tile::tiles[t]->fallOn(level, xt, yt, zt, this, fallDistance);
    if (fallDistance > 3) addLandingDust(t, level->getData(xt, dustY, zt));
}

void Entity::addLandingDust(int tileId, int data) {
    const int count = (int)(Mth::Min(0.2f + std::ceil(fallDistance - 3) / 15, 2.5f) * 150);
    for (int i = 0; i < count; ++i) {
        const float xa = sharedRandom.nextFloat() * 0.2f - 0.1f;
        const float ya = sharedRandom.nextFloat() * 0.1f;
        const float za = sharedRandom.nextFloat() * 0.2f - 0.1f;
        level->addParticle(PARTICLETYPE(blockdust), x, bb.y0, z, xa, ya, za, tileId | data << 8);
    }
}

void Entity::causeFallDamage(float fallDamage2) {}

float Entity::getHeadHeight() {
    return 0;
}

void Entity::moveRelative(float xa, float za, float speed) {
    float dist = sqrt(xa * xa + za * za);
    if (dist < 0.01f) return;

    if (dist < 1) dist = 1;
    dist = speed / dist;
    xa *= dist;
    za *= dist;

    float sin_ = (float)sin(yRot * Mth::PI / 180);
    float cos_ = (float)cos(yRot * Mth::PI / 180);

    xd += xa * cos_ - za * sin_;
    zd += za * cos_ + xa * sin_;
}

void Entity::setLevel(Level* level) {
    this->level = level;
}

void Entity::moveTo(float x, float y, float z, float yRot, float xRot) {
    this->xOld = this->xo = this->x = x;
    this->yOld = this->yo = this->y = y + heightOffset;
    this->zOld = this->zo = this->z = z;
    this->yRot = this->yRotO = yRot;
    this->xRot = this->xRotO = xRot;
    this->setPos(this->x, this->y, this->z);
}

float Entity::distanceTo(Entity* e) {
    float xd = (float)(x - e->x);
    float yd = (float)(y - e->y);
    float zd = (float)(z - e->z);
    return sqrt(xd * xd + yd * yd + zd * zd);
}

float Entity::distanceTo(float x2, float y2, float z2) {
    float xd = (x - x2);
    float yd = (y - y2);
    float zd = (z - z2);
    return sqrt(xd * xd + yd * yd + zd * zd);
}

float Entity::distanceToSqr(float x2, float y2, float z2) {
    float xd = (x - x2);
    float yd = (y - y2);
    float zd = (z - z2);
    return xd * xd + yd * yd + zd * zd;
}

float Entity::distanceToSqr(Entity* e) {
    float xd = x - e->x;
    float yd = y - e->y;
    float zd = z - e->z;
    return xd * xd + yd * yd + zd * zd;
}

void Entity::playerTouch(Player* player) {}

void Entity::push(Entity* e) {
    if (e->rider == this || e->riding == this) return;

    float xa = e->x - x;
    float za = e->z - z;

    float dd = Mth::absMax(xa, za);

    if (dd >= 0.01f) {
        dd = sqrt(dd);
        xa /= dd;
        za /= dd;

        float pow = 1 / dd;
        if (pow > 1) pow = 1;
        xa *= pow;
        za *= pow;

        xa *= 0.05f;
        za *= 0.05f;

        xa *= 1 - pushthrough;
        za *= 1 - pushthrough;

        this->push(-xa, 0, -za);
        e->push(xa, 0, za);
    }
}

void Entity::startRiding(Entity& mount) {
    if (mount.rider) return;
    if (riding) riding->rider = nullptr;
    riding = &mount;
    mount.rider = this;
    level->broadcastRiding(*this);
}

void Entity::stopRiding() {
    if (!riding) return;
    Entity* mount = riding;
    mount->rider = nullptr;
    riding = nullptr;
    stepOff(*mount);
    level->broadcastRiding(*this);
}

// Up and a little to where it looks, onto the first free place; with none it stays where it sat
void Entity::stepOff(const Entity& mount) {
    const Vec3 seat(x, y, z);
    const float flat = Mth::cos(xRot * Mth::DEGRAD);
    const Vec3 way(-Mth::sin(yRot * Mth::DEGRAD) * flat, getHeadHeight() + 1, Mth::cos(yRot * Mth::DEGRAD) * flat);
    const Vec3 place = Vec3(mount.x, mount.y, mount.z) + way.normalized() * StepOffDistance;
    for (int up = 0; up <= StepOffHeight; ++up) {
        setPos(place.x, place.y + up, place.z);
        if (level->getCubes(this, bb).empty()) return;
    }
    setPos(seat.x, seat.y, seat.z);
}

void Entity::rideTick() {
    if (riding->removed) {
        stopRiding();
        return;
    }
    xd = yd = zd = 0;
    tick();
    if (riding) riding->positionRider(*this);
}

void Entity::positionRider(Entity& rider) {
    rider.setPos(x, y + getRideHeight() + rider.getRidingHeight(), z);
}

float Entity::getRideHeight() {
    return bbHeight * 0.75f;
}

float Entity::getRidingHeight() {
    return heightOffset;
}

void Entity::push(float xa, float ya, float za) {
    xd += xa;
    yd += ya;
    zd += za;
}

void Entity::markHurt() {
    this->hurtMarked = true;
}

bool Entity::hurt(const DamageSource& source, int damage) {
    markHurt();
    return false;
}

void Entity::reset() {
    this->_init();
}
void Entity::_init() {
    xo = xOld = x;
    yo = yOld = y;
    zo = zOld = z;
    xRotO = xRot;
    yRotO = yRot;
    onFire = 0;
    removed = false;
    fallDistance = 0;
}

bool Entity::intersects(float x0, float y0, float z0, float x1, float y1, float z1) {
    return bb.intersects(x0, y0, z0, x1, y1, z1);
}

bool Entity::isPickable() {
    return false;
}

bool Entity::isPushable() {
    return false;
}

bool Entity::isShootable() {
    return false;
}

void Entity::awardKillScore(Entity* victim, int score) {}

bool Entity::shouldRender(Vec3& c) {
    if (invisible) return false;
    float xd = x - c.x;
    float yd = y - c.y;
    float zd = z - c.z;
    float distance = xd * xd + yd * yd + zd * zd;
    return shouldRenderAtSqrDistance(distance);
}

bool Entity::shouldRenderAtSqrDistance(float distance) {
    float size = bb.getSize();
    size *= 64.0f * viewScale;
    return distance < size * size;
}

bool Entity::isCreativeModeAllowed() {
    return false;
}

float Entity::getShadowHeightOffs() {
    return bbHeight / 2;
}

bool Entity::isAlive() {
    return !removed;
}

bool Entity::interact(Player* player) {
    return false;
}

void Entity::lerpTo(float x, float y, float z, float yRot, float xRot, int steps) {
    setPos(x, y, z);
    setRot(yRot, xRot);
}

float Entity::getPickRadius() {
    return 0.1f;
}

void Entity::lerpMotion(float xd, float yd, float zd) {
    this->xd = xd;
    this->yd = yd;
    this->zd = zd;
}

void Entity::animateHurt() {}

void Entity::setEquippedSlot(int slot, int item, int auxValue) {}

bool Entity::isSneaking() {
    return false;
}

bool Entity::isPlayer() {
    return false;
}

void Entity::lavaHurt() {
    if (!fireImmune) {
        hurt(DamageSource(DamageCause::Lava), 4);
        setOnFire(30);
    }
}

void Entity::setOnFire(int seconds) {
    if (!isInWaterOrRain()) {
        onFire = Mth::Max(onFire, seconds * SharedConstants::TicksPerSecond);
    }
}

Vec3 Entity::getRandomPointInAABB(Random& random) {
    const float xr = random.nextFloat();
    const float yr = random.nextFloat();
    const float zr = random.nextFloat();
    return Vec3(bb.x0 + xr * (bb.x1 - bb.x0), bb.y0 + yr * (bb.y1 - bb.y0), bb.z0 + zr * (bb.z1 - bb.z0));
}

//   AABB getCollideBox() {
//       return NULL;
//   }

void Entity::burn(int dmg) {
    if (!fireImmune) {
        hurt(DamageSource(DamageCause::Fire), dmg);
    }
}

//   std::string getTexture() {
//       return NULL;
//   }

bool Entity::save(CompoundTag& entityTag) {
    // A mount is kept in the tag of its rider
    if (rider && !rider->removed) return false;
    return saveAsMount(entityTag);
}

bool Entity::saveAsMount(CompoundTag& entityTag) {
    int id = getEntityTypeId();

    if (removed || id == 0) {
        return false;
    }
    entityTag.putInt("id", id);
    saveWithoutId(entityTag);
    return true;
}

void Entity::saveWithoutId(CompoundTag& entityTag) {
    entityTag.put("Pos", ListTag::floats({x, y, z}));
    entityTag.put("Motion", ListTag::floats({xd, yd, zd}));
    entityTag.put("Rotation", ListTag::floats({yRot, xRot}));

    entityTag.putFloat("FallDistance", fallDistance);
    entityTag.putShort("Fire", (short)onFire);
    entityTag.putShort("Air", (short)airSupply);
    entityTag.putBoolean("OnGround", onGround);

    addAdditonalSaveData(entityTag);

    CompoundTag mountTag;
    if (riding && riding->saveAsMount(mountTag)) entityTag.put("Riding", std::move(mountTag));
}

void Entity::load(const CompoundTag& tag) {
    const ListTag& pos = tag.getList("Pos");
    const ListTag& motion = tag.getList("Motion");
    const ListTag& rotation = tag.getList("Rotation");
    setPos(0, 0, 0);

    xd = motion.getFloat(0);
    yd = motion.getFloat(1);
    zd = motion.getFloat(2);

    if (Mth::abs(xd) > 10.0) {
        xd = 0;
    }
    if (Mth::abs(yd) > 10.0) {
        yd = 0;
    }
    if (Mth::abs(zd) > 10.0) {
        zd = 0;
    }

    float xx = pos.getFloat(0);
    float yy = pos.getFloat(1);
    float zz = pos.getFloat(2);

    // Add a small padding if standing next to the world edges
    const float padding = bbWidth * 0.5f + 0.001f;
    xx = Mth::clamp(xx, padding, (float)LEVEL_WIDTH - padding);
    zz = Mth::clamp(zz, padding, (float)LEVEL_DEPTH - padding);

    xo = xOld = x = xx;
    yo = yOld = y = yy;
    zo = zOld = z = zz;

    yRotO = yRot = fmod(rotation.getFloat(0), 360.0f);
    xRotO = xRot = fmod(rotation.getFloat(1), 360.0f);

    fallDistance = tag.getFloat("FallDistance");
    onFire = tag.getShort("Fire");
    airSupply = tag.getShort("Air");
    onGround = tag.getBoolean("OnGround");

    setPos(x, y, z);

    readAdditionalSaveData(tag);
}

//   /*protected*/ const String getEncodeId() {
//       return EntityIO.getEncodeId(this->;
//   }

ItemEntity* Entity::spawnAtLocation(int resource, int count) {
    return spawnAtLocation(resource, count, 0);
}

ItemEntity* Entity::spawnAtLocation(int resource, int count, float yOffs) {
    return spawnAtLocation(new ItemInstance(resource, count, 0), yOffs);
}

ItemEntity* Entity::spawnAtLocation(ItemInstance* itemInstance, float yOffs) {
    ItemEntity* ie = new ItemEntity(level, x, y + yOffs, z, *itemInstance);

    { //@todo:itementity
        delete itemInstance;
        itemInstance = nullptr;
    }

    ie->throwTime = 10;
    level->addEntity(ie);
    return ie;
}

bool Entity::isOnFire() {
    return onFire > 0;
}

bool Entity::interactPreventDefault() {
    return false;
}

//   AABB getCollideAgainstBox(Entity entity) {
//       return NULL;
//   }

//   Vec3 getLookAngle() {
//       return NULL;
//   }

//   void prepareCustomTextures() {
//   }

//   ItemInstance[] getEquipmentSlots() {
//       return NULL;
//   }

bool Entity::isItemEntity() {
    return false;
}

bool Entity::isHangingEntity() {
    return false;
}

int Entity::getAuxData() {
    return 0;
}

void Entity::playStepSound(int xt, int yt, int zt, int t) {
    const Tile::SoundType* soundType = Tile::tiles[t]->soundType;
    if (level->getTile(xt, yt + 1, zt) == Tile::topSnow->id) {
        soundType = Tile::topSnow->soundType;
        level->playSound(
            this, soundType->getStepSound(), soundType->getVolume() * 0.25f, soundType->getPitch()
        ); // was * 0.15f
    } else if (!Tile::tiles[t]->material->isLiquid()) {
        level->playSound(this, soundType->getStepSound(), soundType->getVolume() * 0.25f, soundType->getPitch());
    }
}
