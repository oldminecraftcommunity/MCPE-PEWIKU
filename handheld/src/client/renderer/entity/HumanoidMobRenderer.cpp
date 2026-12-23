#include "HumanoidMobRenderer.h"
#include "EntityRenderDispatcher.h"
#include "../ItemInHandRenderer.h"
#include "../TileRenderer.h"
#include "../../model/HumanoidModel.h"
#include "../../../world/level/tile/Tile.h"
#include "../../../world/entity/player/Player.h"
#include "../../../world/entity/player/Inventory.h"
#include "../../../world/item/ItemInstance.h"
#include "../../../world/item/Item.h"
#include "../../../world/item/ArmorItem.h"
#include "../../../world/item/BowItem.h"

// The second one is for the leggings
static const std::string ArmorTextures[][2] = {
    {"armor/cloth_1.png", "armor/cloth_2.png"}, {"armor/chain_1.png", "armor/chain_2.png"},
    {"armor/iron_1.png", "armor/iron_2.png"},   {"armor/diamond_1.png", "armor/diamond_2.png"},
    {"armor/gold_1.png", "armor/gold_2.png"},
};

HumanoidMobRenderer::HumanoidMobRenderer(HumanoidModel* humanoidModel, float shadow)
    : super(humanoidModel, shadow),
      humanoidModel(humanoidModel),
      armorModel(new HumanoidModel(1.0f)),
      legsArmorModel(new HumanoidModel(0.5f)) {
    armorModel->followPose(humanoidModel);
    legsArmorModel->followPose(humanoidModel);
}

// The width of a baby is halved already
float HumanoidMobRenderer::getShadowRadius(Entity* mob) {
    return EntityRenderer::getShadowRadius(mob);
}

HumanoidMobRenderer::~HumanoidMobRenderer() {
    delete armorModel;
    delete legsArmorModel;
}

void HumanoidMobRenderer::onGraphicsReset() {
    super::onGraphicsReset();
    armorModel->onGraphicsReset();
    legsArmorModel->onGraphicsReset();
}

int HumanoidMobRenderer::prepareArmor(Mob* mob, int layer, float a) {
    ItemInstance* item = mob->getArmor(layer);
    if (!ItemInstance::isArmorItem(item)) return -1;

    const bool legs = layer == ArmorItem::SLOT_LEGS;
    const ArmorItem* armorItem = (ArmorItem*)item->getItem();
    bindTexture(ArmorTextures[armorItem->modelIndex][legs ? 1 : 0]);

    HumanoidModel* model = legs ? legsArmorModel : armorModel;
    model->head.visible = layer == ArmorItem::SLOT_HEAD;
    model->body.visible = layer == ArmorItem::SLOT_TORSO || legs;
    model->arm0.visible = layer == ArmorItem::SLOT_TORSO;
    model->arm1.visible = layer == ArmorItem::SLOT_TORSO;
    model->leg0.visible = legs || layer == ArmorItem::SLOT_FEET;
    model->leg1.visible = legs || layer == ArmorItem::SLOT_FEET;
    setArmor(model);
    return 1;
}

void HumanoidMobRenderer::renderHand() {
    humanoidModel->attackTime = 0;
    humanoidModel->setupAnim(0, 0, 0, 0, 0, 1 / 16.0f);

    //@attn @cuberender @enableClientState @vertexarray
    glEnableClientState2(GL_VERTEX_ARRAY);
    glEnableClientState2(GL_TEXTURE_COORD_ARRAY);
    //glEnableClientState2(GL_COLOR_ARRAY);
    humanoidModel->arm0.render(1 / 16.0f);
    glDisableClientState2(GL_VERTEX_ARRAY);
    glDisableClientState2(GL_TEXTURE_COORD_ARRAY);
    //glDisableClientState2(GL_COLOR_ARRAY);
}

void HumanoidMobRenderer::additionalRendering(Mob* mob, float a) {
    ItemInstance* item = mob->getCarriedItem();
    if (item != nullptr && item->count > 0) {
        glPushMatrix2();
        if (mob->isBaby()) {
            glTranslatef2(0, 10 / 16.0f, 0);
            glRotatef2(-20, -1, 0, 0);
            glScalef2(0.5f, 0.5f, 0.5f);
        }
        humanoidModel->arm0.translateTo(1 / 16.0f);
        const bool isBow = item->id == Item::bow->id;
        if (!isBow) glTranslatef2(humanoidModel->gripX / 16.0f, humanoidModel->gripY / 16.0f, 1.0f / 16.0f);

        // A mirrored item has its faces turned over, which two-sided lighting has to know
        if (item->id < 256 && TileRenderer::canRender(Tile::tiles[item->id]->getRenderShape())) {
            const float s = 6.0f / 16.0f;
            glTranslatef2(0.0f, 3.0f / 16.0f, -5 / 16.0f);
            glRotatef2(200.0f, 1.0f, 0.0f, 0.0f);
            glRotatef2(45.0f, 0.0f, 1.0f, 0.0f);
            glScalef2(s, s, s);
        } else if (isBow) {
            const float s = 10.0f / 16.0f;
            glTranslatef2(-1 / 16.0f, 9 / 16.0f, 6 / 16.0f);
            glRotatef2(-20, 0, 1, 0);
            glScalef2(s, -s, s);
            glFrontFace(GL_CW);
            glRotatef2(-100, 1, 0, 0);
            glRotatef2(45, 0, 1, 0);
        } else if (Item::items[item->id]->isHandEquipped()) {
            float s = 10.0f / 16.0f;
            glTranslatef2(0.0f, 3.0f / 16.0f, 0.0f);
            glScalef2(s, -s, s);
            glFrontFace(GL_CW);
            glRotatef2(-100.0f, 1.0f, 0.0f, 0.0f);
            glRotatef2(45.0f, 0.0f, 1.0f, 0.0f);
        } else {
            float s = 6 / 16.0f;
            glTranslatef2(+4 / 16.0f, +3 / 16.0f, -3 / 16.0f);
            glScalef2(s, s, s);
            glRotatef2(60.0f, 0.0f, 0.0f, 1.0f);
            glRotatef2(-90.0f, 1.0f, 0.0f, 0.0f);
            glRotatef2(20.0f, 0.0f, 0.0f, 1.0f);
        }
        entityRenderDispatcher->itemInHandRenderer->renderItem(mob, item, entityRenderDispatcher->getLight());
        glFrontFace(GL_CCW);
        glPopMatrix2();
    }
}

void HumanoidMobRenderer::render(Entity* mob_, float x, float y, float z, float rot, float a) {
    Mob* mob = (Mob*)mob_;
    ItemInstance* carriedItem = mob->getCarriedItem();
    if (carriedItem != nullptr) humanoidModel->holdingRightHand = true;

    humanoidModel->sneaking = mob->isSneaking();

    super::render(mob_, x, y, z, rot, a);
    humanoidModel->holdingRightHand = false;
}
