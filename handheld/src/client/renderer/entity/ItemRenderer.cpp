#include "ItemRenderer.h"
#include "EntityRenderDispatcher.h"
#include "../../gui/style/Colors.h"
#include "../EntityTileRenderer.h"
#include "../LightTexture.h"
#include "../Tesselator.h"
#include "../TileRenderer.h"
#include "../Textures.h"
#include "../tileentity/ChestRenderer.h"
#include "../../gui/Font.h"
#include "../../../world/entity/item/ItemEntity.h"
#include "../../../world/item/ItemInstance.h"
#include "../../../world/level/tile/LeafTile.h"
#include "../../../util/Mth.h"
#include "../../../util/Random.h"
#include "EntityRenderer.h"
#include "../ItemInHandRenderer.h"
#include "../../gui/Gui.h"
#include "../../../world/item/Item.h"

static bool isChest(const ItemInstance& item) {
    return item.id < 256 && Tile::tiles[item.id]->getRenderShape() == Tile::SHAPE_ENTITYTILE_ANIMATED;
}

static const char* const TileTexture = "terrain.png";
static const char* const ItemTexture = "gui/items.png";

static const char* getIconTexture(const ItemInstance& item) {
    if (item.id >= 256) return ItemTexture;
    return isChest(item) ? ChestRenderer::Texture : TileTexture;
}

/*static*/
TileRenderer* ItemRenderer::tileRenderer = new TileRenderer();

ItemRenderer::ItemRenderer() = default;

void ItemRenderer::teardown_static() {
    if (tileRenderer) {
        delete tileRenderer;
        tileRenderer = nullptr;
    }
}

void ItemRenderer::render(Entity* itemEntity_, float x, float y, float z, float rot, float a) {
    ItemEntity* itemEntity = (ItemEntity*)itemEntity_;
    random.setSeed(187);
    ItemInstance* item = &itemEntity->item;

    glPushMatrix2();
    float bob = Mth::sin((itemEntity->age + a) / 10.0f + itemEntity->bobOffs) * 0.1f + 0.1f;
    float spin = ((itemEntity->age + a) / 20.0f + itemEntity->bobOffs) * Mth::RADDEG;

    int count = 1;
    if (item->count > 20)
        count = 4;
    else if (item->count > 5)
        count = 3;
    else if (item->count > 1)
        count = 2;

    glTranslatef2((float)x, (float)y + bob, (float)z);
    //glEnable2(GL_RESCALE_NORMAL);
    const LightTexture::Color& light = entityRenderDispatcher->getLight();
    if (item->id < 256 && TileRenderer::canRender(Tile::tiles[item->id]->getRenderShape())) {
        glRotatef2(spin, 0, 1, 0);

        bindTexture("terrain.png");
        float s = 1 / 4.0f;
        //if (!Tile::tiles[item->id]->isCubeShaped() && item->id != Tile::stoneSlabHalf->id) {
        const int shape = Tile::tiles[item->id]->getRenderShape();
        if (shape == Tile::SHAPE_CROSS_TEXTURE || shape == Tile::SHAPE_TORCH) s = 0.5f;

        glScalef2(s, s, s);
        for (int i = 0; i < count; i++) {
            if (i > 0) {
                glPushMatrix2();
                float xo = (random.nextFloat() * 2 - 1) * 0.2f / s;
                float yo = (random.nextFloat() * 2 - 1) * 0.2f / s;
                float zo = (random.nextFloat() * 2 - 1) * 0.2f / s;
                glTranslatef2(xo, yo, zo);
            }
            entityRenderDispatcher->itemInHandRenderer->renderItem(nullptr, item, light);
            //tileRenderer->renderTile(Tile::tiles[item->id], item->getAuxValue());
            if (i > 0) glPopMatrix2();
        }
    } else {
        glScalef2(1 / 2.0f, 1 / 2.0f, 1 / 2.0f);
        int icon = item->getIcon();
        if (item->id < 256) {
            bindTexture("terrain.png");
        } else {
            bindTexture("gui/items.png");
        }
        Tesselator& t = Tesselator::instance;

        float u0 = ((icon % 16) * 16 + 0) / 256.0f;
        float u1 = ((icon % 16) * 16 + 16) / 256.0f;
        float v0 = ((icon / 16) * 16 + 0) / 256.0f;
        float v1 = ((icon / 16) * 16 + 16) / 256.0f;

        float r = 1.0f;
        float xo = 0.5f;
        float yo = 0.25f;

        // glRotatef2(-playerRotX, 1, 0, 0);
        for (int i = 0; i < count; i++) {
            glPushMatrix2();
            if (i > 0) {
                float _xo = (random.nextFloat() * 2 - 1) * 0.3f;
                float _yo = (random.nextFloat() * 2 - 1) * 0.3f;
                float _zo = (random.nextFloat() * 2 - 1) * 0.3f;
                glTranslatef2(_xo, _yo, _zo);
            }
            glRotatef2(180 - entityRenderDispatcher->playerRotY, 0, 1, 0);
            t.begin();
            const int color = item->getColor();
            t.color(
                (color >> 16 & 255) / 255.0f * light.r, (color >> 8 & 255) / 255.0f * light.g,
                (color & 255) / 255.0f * light.b
            );
            //t.normal(0, 1, 0);
            t.vertexUV(0 - xo, 0 - yo, 0, u0, v1);
            t.vertexUV(r - xo, 0 - yo, 0, u1, v1);
            t.vertexUV(r - xo, 1 - yo, 0, u1, v0);
            t.vertexUV(0 - xo, 1 - yo, 0, u0, v0);
            //t.end();
            t.draw();

            glPopMatrix2();
        }
    }
    //glDisable2(GL_RESCALE_NORMAL);
    glPopMatrix2();
}

void ItemRenderer::renderGuiItems(Textures* textures, const std::vector<GuiItem>& items) {
    Tesselator& t = Tesselator::instance;
    glEnable2(GL_BLEND);
    for (const char* texture : {TileTexture, ChestRenderer::Texture, ItemTexture}) {
        bool isUsed = false;
        for (const GuiItem& gui : items) {
            if (!gui.item || !Item::items[gui.item->id] || getIconTexture(*gui.item) != texture) continue;
            if (!isUsed) t.begin();
            isUsed = true;
            addGuiItem(gui);
        }
        if (!isUsed) continue;
        textures->loadAndBindTexture(texture);
        t.draw();
    }
}

void ItemRenderer::renderGuiItem(
    Textures* textures, const ItemInstance* item, float x, float y, float size, float light
) {
    renderGuiItems(textures, {GuiItem(item, x, y, size, light)});
}

void ItemRenderer::addGuiItem(const GuiItem& gui) {
    constexpr float CubeSize = 9 / 16.0f;
    Tesselator& t = Tesselator::instance;
    const ItemInstance& item = *gui.item;
    const float alpha = item.count > 0 ? 1 : 0.375f;

    if (item.id < 256 && TileRenderer::canRender(Tile::tiles[item.id]->getRenderShape())) {
        t.tilt(gui.x + gui.size / 2, gui.y + gui.size / 2, gui.size * CubeSize);
        if (isChest(item)) {
            EntityTileRenderer::instance->addIcon(gui.light, alpha);
        } else {
            Tile* tile = item.id == Tile::grass->id ? Tile::grass_carried : Tile::tiles[item.id];
            tileRenderer->renderGuiTile(tile, item.getAuxValue(), gui.light, alpha);
        }
        t.resetTilt();
        return;
    }

    const int icon = item.getIcon();
    if (icon < 0) return;
    const float u = (icon % 16) / 16.0f, v = (icon / 16) / 16.0f;
    const float right = gui.x + gui.size, bottom = gui.y + gui.size;
    t.shadedColor(item.getColor(), gui.light, alpha);
    t.vertexUV(gui.x, bottom, 0, u, v + 1 / 16.0f);
    t.vertexUV(right, bottom, 0, u + 1 / 16.0f, v + 1 / 16.0f);
    t.vertexUV(right, gui.y, 0, u + 1 / 16.0f, v);
    t.vertexUV(gui.x, gui.y, 0, u, v);
}

// Without the opacity
static int mixColors(int from, int to, float share) {
    const auto mix = [&](int shift) {
        const int start = from >> shift & 0xff, end = to >> shift & 0xff;
        return (int)std::lround(start + (end - start) * share) << shift;
    };
    return mix(16) | mix(8) | mix(0);
}

void ItemRenderer::renderGuiItemDecorations(const ItemInstance* item, float x, float y, float light) {
    if (!item) return;
    if (item->count > 0 && item->isDamaged()) {
        const float whole = 1 - (float)item->getDamageValue() / (float)item->getMaxDamage();
        Tesselator& t = Tesselator::instance;
        fillRect(t, x + 2, y + 13, 13, 1, 0x000000);
        const auto getColor = [=](int broken, int unbroken) {
            return mixColors(0, mixColors(broken, unbroken, whole), light);
        };
        fillRect(t, x + 2, y + 13, 12, 1, getColor(ControlColors::BrokenTrack, ControlColors::WholeTrack));
        fillRect(
            t, x + 2, y + 13, std::floor(whole * 13 + 0.5f), 1, getColor(ControlColors::Broken, ControlColors::Whole)
        );
        glColor4f2(1, 1, 1, 1);
    }
}

void ItemRenderer::fillRect(Tesselator& t, float x, float y, float w, float h, int c) {
    t.begin();
    t.color(c);
    t.vertex(x + 0, y + 0, 0);
    t.vertex(x + 0, y + h, 0);
    t.vertex(x + w, y + h, 0);
    t.vertex(x + w, y + 0, 0);
    t.draw();
}
