#include "MobFlameParticle.h"

#include <cmath>

MobFlameParticle::MobFlameParticle(Level* level, float x, float y, float z)
    : super(level, x, y, z, 0, 0, 0), burningEntityId(-1), xOffset(0), yOffset(0), zOffset(0), rise(0) {
    lifetime = 25;
    size *= 3;
    viewOffset = -0.25f;
}

void MobFlameParticle::setEntity(Entity* e) {
    burningEntityId = e->entityId;
    const float halfWidth = 0.5f * e->bbWidth;
    y += 0.7f;
    yo = y;
    const float zo = (z - e->z) * halfWidth + (sharedRandom.nextFloat() * 2 - 1) * 0.1f;
    const float xo = (x - e->x) * halfWidth + (sharedRandom.nextFloat() * 2 - 1) * 0.1f;
    xOffset = xo;
    yOffset = y - e->y;
    zOffset = zo;
    rise = 0.005f * e->bbHeight;
}

void MobFlameParticle::tick() {
    xo = x;
    yo = y;
    zo = z;

    yOffset += rise;
    Entity* e = burningEntityId >= 0 ? level->getEntity(burningEntityId) : nullptr;
    if (!e) {
        rise += 0.002f;
    } else if (e->isOnFire()) {
        rise += 0.002f * e->bbHeight;
        x = e->x + xOffset;
        y = e->y + yOffset;
        z = e->z + zOffset;
    } else {
        lifetime = 0;
    }

    if (age++ >= lifetime) remove();
}

void MobFlameParticle::render(Tesselator& t, float a, float xa, float ya, float za, float xa2, float za2) {
    if (age >= lifetime) return;
    const float v0 = std::floor((age + a) / lifetime * FRAMES) / FRAMES;
    renderQuad(t, a, xa, ya, za, xa2, za2, 0, 1, v0, v0 + 1.0f / FRAMES);
}

int MobFlameParticle::getParticleTexture() {
    return ParticleEngine::FLAME_TEXTURE;
}

CellLight MobFlameParticle::getLight() {
    return CellLight(Level::MAX_BRIGHTNESS, 0);
}
