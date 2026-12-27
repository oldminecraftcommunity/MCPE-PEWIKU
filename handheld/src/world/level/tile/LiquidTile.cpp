#include "LiquidTile.h"

#include <cmath>

#include "../../../util/Mth.h"
#include "../../../util/Random.h"
#include "../material/Material.h"
#include "../Level.h"
#include "FireTile.h"

float LiquidTile::getHeight(int d) {
    //        if (d == 0) d++; // NM
    if (d >= 8) d = 0;
    float h = (d + 1) / 9.0f;
    return h;
}

int LiquidTile::getTexture(int face) {
    if (face == 0 || face == 1) {
        return tex;
    } else {
        return tex + 1;
    }
}

bool LiquidTile::isCubeShaped() {
    return false;
}

bool LiquidTile::isSolidRender() {
    return false;
}

bool LiquidTile::mayPick(int data, bool liquid) {
    return liquid && data == 0;
}

bool LiquidTile::shouldRenderFace(LevelSource* level, int x, int y, int z, int face) {
    const Material* m = level->getMaterial(x, y, z);
    if (m == this->material) return false;
    if (m == Material::ice) return false;
    if (face == 1) return true;
    return Tile::shouldRenderFace(level, x, y, z, face);
}

AABB* LiquidTile::getAABB(Level* level, int x, int y, int z) {
    return nullptr;
}

bool LiquidTile::isPathfindable(LevelSource* level, const TilePos& from, int x, int y, int z) {
    return material != Material::lava;
}

int LiquidTile::getRenderShape() {
    return Tile::SHAPE_WATER;
}

int LiquidTile::getResource(int data, Random* random) {
    return 0;
}

int LiquidTile::getResourceCount(Random* random) {
    return 0;
}

int LiquidTile::getColor(LevelSource* level, int x, int y, int z) {
    return 0x999999ff;
}

void LiquidTile::handleEntityInside(Level* level, int x, int y, int z, Entity* e, Vec3& current) {
    Vec3 flow = getFlow(level, x, y, z);
    current.x += flow.x * .5f;
    current.y += flow.y * .5f;
    current.z += flow.z * .5f;
}

int LiquidTile::getTickDelay() {
    if (material == Material::water) return 5;
    if (material == Material::lava) return 30;
    return 0;
}

CellLight LiquidTile::getLight(LevelSource* level, int x, int y, int z) {
    const CellLight light = level->getLight(x, y, z);
    return level->isOpenAbove(x, y, z) ? CellLight::brighter(light, level->getLight(x, y + 1, z)) : light;
}

void LiquidTile::tick(Level* level, int x, int y, int z, Random* random) {
    Tile::tick(level, x, y, z, random);
}

int LiquidTile::getRenderLayer() {
    return (material == Material::water) ? Tile::RENDERLAYER_BLEND : Tile::RENDERLAYER_OPAQUE;
}

void LiquidTile::animateTick(Level* level, int x, int y, int z, Random* random) {
    if (material == Material::water && random->nextInt(16) == 0) {
        int d = level->getData(x, y, z);
        if (d > 0 && d < 8) {
            //level->playSound(x + 0.5f, y + 0.5f, z + 0.5f, "liquid.water", random->nextFloat() * 0.25f + 0.75f, random->nextFloat() + 0.5f);
        }
    }
    if (material == Material::lava && level->getTile(x, y + 1, z) == 0) {
        if (random->nextInt(100) == 0) {
            float xx = x + random->nextFloat();
            float zz = z + random->nextFloat();
            level->addParticle(PARTICLETYPE(lava), xx, y + 0.5f, zz, 0, 0, 0);
            //level->playSound(xx, y + 0.5f, zz, "liquid.lavapop", 0.2f + random->nextFloat() * 0.2f, 0.9f + random->nextFloat() * 0.15f);
        }
        if (random->nextInt(100) == 0) {
            //level->playSound(x + 0.5f, y + 0.5f, z + 0.5f, "liquid.lava", 0.2f + random->nextFloat() * 0.2f, 0.9f + random->nextFloat() * 0.15f);
        }
    }
    if (material == Material::lava) {
        if (level->getMaterial(x, y + 1, z) == Material::air && !level->isSolidRenderTile(x, y + 1, z)) {
            if (random->nextInt(100) == 0) {
                float xx = x + random->nextFloat();
                float yy = y + yy1;
                float zz = z + random->nextFloat();
                level->addParticle(PARTICLETYPE(lava), xx, yy, zz, 0, 0, 0);
            }
        }
    }
    if (random->nextInt(10) == 0 && level->isTopSolidBlocking(x, y - 1, z) &&
        !level->getMaterial(x, y - 2, z)->blocksMotion()) {
        float xx = x + random->nextFloat();
        float yy = y - 1.05f;
        float zz = z + random->nextFloat();
        if (material == Material::water) {
            level->addParticle(PARTICLETYPE(dripWater), xx, yy, zz, 0, 0, 0);
        } else {
            level->addParticle(PARTICLETYPE(dripLava), xx, yy, zz, 0, 0, 0);
        }
    }
}

float LiquidTile::getSlopeAngle(LevelSource* level, int x, int y, int z, const Material* m) {
    Vec3 flow;
    if (m == Material::water) flow = ((LiquidTile*)Tile::water)->getFlow(level, x, y, z);
    if (m == Material::lava) flow = ((LiquidTile*)Tile::lava)->getFlow(level, x, y, z);
    if (flow.x == 0 && flow.z == 0) return -1000;
    return atan2(flow.z, flow.x) - Mth::PI * 0.5f;
}

void LiquidTile::onPlace(Level* level, int x, int y, int z) {
    solidifyNextToWater(level, x, y, z);
}

void LiquidTile::neighborChanged(Level* level, int x, int y, int z, int type) {
    solidifyNextToWater(level, x, y, z);
}

LiquidTile::LiquidTile(int id, const Material* material)
    : Tile(id, (material == Material::lava ? 14 : 12) * 16 + 13, material) {
    float yo = 0;
    float e = 0;

    setShape(0 + e, 0 + yo, 0 + e, 1 + e, 1 + yo, 1 + e);
    setTicking(true);
}

void LiquidTile::fizz(Level* level, int x, int y, int z) {
    //level->playSound(x + 0.5f, y + 0.5f, z + 0.5f, "random.fizz", 0.5f, 2.6f + (level->random.nextFloat() - level->random.nextFloat()) * 0.8f);
    for (int i = 0; i < 8; i++) {
        level->addParticle(
            PARTICLETYPE(largesmoke), (float)x + Mth::random(), (float)y + 1.2f, (float)z + Mth::random(), 0, 0, 0
        );
    }
}

void LiquidTile::trySpreadFire(Level* level, int x, int y, int z, Random* random) {
    if (level->instaTick || !level->getRule(WorldRule::FireSpread)) return;

    constexpr int sides[6][3] = {{1, 0, 0}, {-1, 0, 0}, {0, 1, 0}, {0, -1, 0}, {0, 0, 1}, {0, 0, -1}};
    for (int i = 0; i < 10; i++) {
        const int xt = x + random->nextInt(3) - 1;
        const int yt = y + random->nextInt(3) - 1;
        const int zt = z + random->nextInt(3) - 1;
        if (!level->getMaterial(xt, yt, zt)->isFlammable()) continue;

        for (int s = 0; s < 6; s++) {
            const int xs = xt + sides[s][0];
            const int ys = yt + sides[s][1];
            const int zs = zt + sides[s][2];
            if (level->getTile(xs, ys, zs) == 0) {
                level->setTile(xs, ys, zs, Tile::fire->id);
                return;
            }
        }
    }
}

int LiquidTile::getDepth(Level* level, int x, int y, int z) {
    if (level->getMaterial(x, y, z) != material)
        return -1;
    else
        return level->getData(x, y, z);
}

int LiquidTile::getRenderedDepth(LevelSource* level, int x, int y, int z) {
    if (level->getMaterial(x, y, z) != material) return -1;
    int d = level->getData(x, y, z);
    if (d >= 8) d = 0;
    return d;
}

bool LiquidTile::solidify(Level* level, int x, int y, int z, int xn, int yn, int zn) {
    if (material != Material::lava) return false;
    if (level->getMaterial(xn, yn, zn) != Material::water || yn < y) return false;

    const int data = level->getData(x, y, z);
    if (data == 0) {
        level->setTile(x, y, z, Tile::obsidian->id);
    } else if (data <= 4) {
        level->setTile(x, y, z, Tile::stoneBrick->id);
    } else {
        return false;
    }
    if (!level->instaTick) fizz(level, x, y, z);
    return true;
}

void LiquidTile::solidifyNextToWater(Level* level, int x, int y, int z) {
    if (solidify(level, x, y, z, x, y, z + 1)) return;
    if (solidify(level, x, y, z, x, y, z - 1)) return;
    if (solidify(level, x, y, z, x + 1, y, z)) return;
    if (solidify(level, x, y, z, x - 1, y, z)) return;
    solidify(level, x, y, z, x, y + 1, z);
}

Vec3 LiquidTile::getFlow(LevelSource* level, int x, int y, int z) {
    Vec3 flow(0, 0, 0);
    int mid = getRenderedDepth(level, x, y, z);
    for (int d = 0; d < 4; d++) {

        int xt = x;
        int yt = y;
        int zt = z;

        if (d == 0) xt--;
        if (d == 1) zt--;
        if (d == 2) xt++;
        if (d == 3) zt++;

        int t = getRenderedDepth(level, xt, yt, zt);
        if (t < 0) {
            if (!level->getMaterial(xt, yt, zt)->blocksMotion()) {
                t = getRenderedDepth(level, xt, yt - 1, zt);
                if (t >= 0) {
                    int dir = t - (mid - 8);
                    flow = flow.add((float)((xt - x) * dir), (float)((yt - y) * dir), (float)((zt - z) * dir));
                }
            }
        } else {
            if (t >= 0) {
                int dir = t - mid;
                flow = flow.add((float)((xt - x) * dir), (float)((yt - y) * dir), (float)((zt - z) * dir));
            }
        }
    }
    if (level->getData(x, y, z) >= 8) {
        bool ok = false;
        if (ok || shouldRenderFace(level, x, y, z - 1, 2)) ok = true;
        if (ok || shouldRenderFace(level, x, y, z + 1, 3)) ok = true;
        if (ok || shouldRenderFace(level, x - 1, y, z, 4)) ok = true;
        if (ok || shouldRenderFace(level, x + 1, y, z, 5)) ok = true;
        if (ok || shouldRenderFace(level, x, y + 1, z - 1, 2)) ok = true;
        if (ok || shouldRenderFace(level, x, y + 1, z + 1, 3)) ok = true;
        if (ok || shouldRenderFace(level, x - 1, y + 1, z, 4)) ok = true;
        if (ok || shouldRenderFace(level, x + 1, y + 1, z, 5)) ok = true;
        if (ok) flow = flow.normalized().add(0, -6, 0);
    }
    flow = flow.normalized();
    return flow;
}
