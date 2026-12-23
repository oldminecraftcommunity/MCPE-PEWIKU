#include "PlayerRenderer.h"
#include "EntityRenderDispatcher.h"
#include "../../../world/entity/player/Player.h"
#include "../../../world/level/Level.h"

PlayerRenderer::PlayerRenderer(HumanoidModel* humanoidModel, float shadow) : super(humanoidModel, shadow) {}

void PlayerRenderer::setupPosition(Entity* mob, float x, float y, float z) {
    Player* player = (Player*)mob;
    if (player->isAlive() && player->isSleeping()) {
        return super::setupPosition(mob, x + player->bedOffsetX, y + player->bedOffsetY, z + player->bedOffsetZ);
    }
    return super::setupPosition(mob, x, y, z);
}

void PlayerRenderer::setupRotations(Entity* mob, float bob, float bodyRot, float a) {
    Player* player = (Player*)mob;
    if (player->isAlive() && player->isSleeping()) {
        glRotatef(player->getSleepRotation(), 0, 1, 0);
        glRotatef(getFlipDegrees(player), 0, 0, 1);
        glRotatef(270, 0, 1, 0);
        return;
    }
    super::setupRotations(mob, bob, bodyRot, a);
}

void PlayerRenderer::renderName(Mob* mob, float x, float y, float z) {
    //@todo: figure out how to handle HideGUI
    if (mob != entityRenderDispatcher->cameraEntity && mob->level->adventureSettings.showNameTags) {
        renderNameTag(mob, ((Player*)mob)->name, x, y, z, 32);
    }
}
