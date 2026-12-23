#include "SheepRenderer.h"
#include "../../../world/entity/animal/Sheep.h"
#include "EntityRenderDispatcher.h"
#include "../gles.h"

SheepRenderer::SheepRenderer(Model* model, Model* armor, float shadow) : super(model, shadow) {
    setArmor(armor);
}

SheepRenderer::~SheepRenderer() {
    delete getArmor();
}

int SheepRenderer::prepareArmor(Mob* mob, int layer, float a) {
    Sheep* sheep = (Sheep*)mob;

    if (layer == 0 && !sheep->isSheared()) {
        bindTexture("mob/sheep_fur.png");
        setWoolColor(sheep->getColor());
        return 1;
    }
    return -1;
}

// The wool of the head and the legs, and what shears leave on the body, has the colour of the sheep
void SheepRenderer::renderModel(Mob* mob, float time, float r, float bob, float yRot, float xRot, float scale) {
    super::renderModel(mob, time, r, bob, yRot, xRot, scale);

    const int color = ((Sheep*)mob)->getColor();
    if (color == 0) return;
    bindTexture("mob/sheep_wool.png");
    setWoolColor(color);
    super::renderModel(mob, time, r, bob, yRot, xRot, scale);
}

void SheepRenderer::setWoolColor(int color) {
    const LightTexture::Color& light = entityRenderDispatcher->getLight();
    glColor4f2(light.r * Sheep::COLOR[color][0], light.g * Sheep::COLOR[color][1], light.b * Sheep::COLOR[color][2], 1);
}
