#include "EntityRenderer.h"

#include "../Tesselator.h"
#include "../Textures.h"
#include "../gles.h"
#include "../../../world/entity/Entity.h"
#include "../../../world/phys/AABB.h"
#include "EntityRenderDispatcher.h"
#include "../LevelRenderer.h"
#include "../../Minecraft.h"
#include "../../particle/MobFlameParticle.h"
#include "../../../util/Random.h"

EntityRenderDispatcher* EntityRenderer::entityRenderDispatcher = nullptr;

EntityRenderer::EntityRenderer() : shadowScale(1) {}

float EntityRenderer::getShadowRadius(Entity* entity) {
    return entity->bbWidth * shadowScale;
}

void EntityRenderer::bindTexture(const std::string& resourceName) {
    entityRenderDispatcher->textures->loadAndBindTexture(resourceName);
}

//bool bindTexture(std::string urlTexture, std::string backupTexture) {
//    Textures t = entityRenderDispatcher.textures;

//    int id = t.loadHttpTexture(urlTexture, backupTexture);
//    if (id >= 0) {
//        t.bind(id);
//        return true;
//    } else {
//        return false;
//    }
//}

/*static*/
void EntityRenderer::render(const AABB& bb, float xo, float yo, float zo) {
    glDisable2(GL_TEXTURE_2D);
    Tesselator& t = Tesselator::instance;
    glColor4f2(1, 1, 1, 1);
    t.begin();
    t.offset(xo, yo, zo);
    //t.normal(0, 0, -1);
    t.vertex(bb.x0, bb.y1, bb.z0);
    t.vertex(bb.x1, bb.y1, bb.z0);
    t.vertex(bb.x1, bb.y0, bb.z0);
    t.vertex(bb.x0, bb.y0, bb.z0);

    //t.normal(0, 0, 1);
    t.vertex(bb.x0, bb.y0, bb.z1);
    t.vertex(bb.x1, bb.y0, bb.z1);
    t.vertex(bb.x1, bb.y1, bb.z1);
    t.vertex(bb.x0, bb.y1, bb.z1);

    //t.normal(0, -1, 0);
    t.vertex(bb.x0, bb.y0, bb.z0);
    t.vertex(bb.x1, bb.y0, bb.z0);
    t.vertex(bb.x1, bb.y0, bb.z1);
    t.vertex(bb.x0, bb.y0, bb.z1);

    //t.normal(0, 1, 0);
    t.vertex(bb.x0, bb.y1, bb.z1);
    t.vertex(bb.x1, bb.y1, bb.z1);
    t.vertex(bb.x1, bb.y1, bb.z0);
    t.vertex(bb.x0, bb.y1, bb.z0);

    //t.normal(-1, 0, 0);
    t.vertex(bb.x0, bb.y0, bb.z1);
    t.vertex(bb.x0, bb.y1, bb.z1);
    t.vertex(bb.x0, bb.y1, bb.z0);
    t.vertex(bb.x0, bb.y0, bb.z0);

    //t.normal(1, 0, 0);
    t.vertex(bb.x1, bb.y0, bb.z0);
    t.vertex(bb.x1, bb.y1, bb.z0);
    t.vertex(bb.x1, bb.y1, bb.z1);
    t.vertex(bb.x1, bb.y0, bb.z1);
    t.offset(0, 0, 0);
    t.draw();
    glEnable2(GL_TEXTURE_2D);
    // model.render(0, 1)
}

/*static*/
void EntityRenderer::renderFlat(const AABB& bb) {
    Tesselator& t = Tesselator::instance;
    t.begin();
    t.vertex(bb.x0, bb.y1, bb.z0);
    t.vertex(bb.x1, bb.y1, bb.z0);
    t.vertex(bb.x1, bb.y0, bb.z0);
    t.vertex(bb.x0, bb.y0, bb.z0);
    t.vertex(bb.x0, bb.y0, bb.z1);
    t.vertex(bb.x1, bb.y0, bb.z1);
    t.vertex(bb.x1, bb.y1, bb.z1);
    t.vertex(bb.x0, bb.y1, bb.z1);
    t.vertex(bb.x0, bb.y0, bb.z0);
    t.vertex(bb.x1, bb.y0, bb.z0);
    t.vertex(bb.x1, bb.y0, bb.z1);
    t.vertex(bb.x0, bb.y0, bb.z1);
    t.vertex(bb.x0, bb.y1, bb.z1);
    t.vertex(bb.x1, bb.y1, bb.z1);
    t.vertex(bb.x1, bb.y1, bb.z0);
    t.vertex(bb.x0, bb.y1, bb.z0);
    t.vertex(bb.x0, bb.y0, bb.z1);
    t.vertex(bb.x0, bb.y1, bb.z1);
    t.vertex(bb.x0, bb.y1, bb.z0);
    t.vertex(bb.x0, bb.y0, bb.z0);
    t.vertex(bb.x1, bb.y0, bb.z0);
    t.vertex(bb.x1, bb.y1, bb.z0);
    t.vertex(bb.x1, bb.y1, bb.z1);
    t.vertex(bb.x1, bb.y0, bb.z1);
    t.draw();
}

void EntityRenderer::init(EntityRenderDispatcher* entityRenderDispatcher) {
    this->entityRenderDispatcher = entityRenderDispatcher;
}

Font* EntityRenderer::getFont() {
    return entityRenderDispatcher->getFont();
}

static Random particleRandom;

static bool oneIn(int n) {
    return particleRandom.nextFloat() < 1.0f / n;
}

void EntityRenderer::postRender(Entity* entity) {
    if (!entity->isOnFire()) return;
    // 0.12 rolls once a frame; three rolls a tick
    const int rolls = entityRenderDispatcher->minecraft->getTicksThisFrame() * 3;
    for (int i = 0; i < rolls; ++i) {
        if (oneIn(30))
            emitFlame(entity);
        else if (oneIn(6))
            emitSmoke(entity);
    }
}

void EntityRenderer::emitFlame(Entity* entity) {
    const Vec3 p = entity->getRandomPointInAABB(particleRandom);
    Particle* flame = entityRenderDispatcher->minecraft->levelRenderer->createParticle(
        "mobFlame", p.x, entity->bb.y0, p.z, 0, 0, 0, 0
    );
    if (flame) ((MobFlameParticle*)flame)->setEntity(entity);
}

void EntityRenderer::emitSmoke(Entity* entity) {
    Vec3 p = entity->getRandomPointInAABB(particleRandom);
    if (p.y < entity->y) p.y += 1;
    Particle* smoke = entityRenderDispatcher->minecraft->levelRenderer->createParticle(
        "largesmoke", p.x, p.y, p.z, entity->xd * 0.5f, 0, entity->zd * 0.5f, 0
    );
    if (smoke) smoke->setLifetime(smoke->getLifetime() / 2);
}
