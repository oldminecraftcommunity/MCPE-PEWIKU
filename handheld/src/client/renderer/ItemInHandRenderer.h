#ifndef NET_MINECRAFT_CLIENT_RENDERER__ItemInHandRenderer_H__
#define NET_MINECRAFT_CLIENT_RENDERER__ItemInHandRenderer_H__

//package net.minecraft.client.renderer;

#include "LightTexture.h"
#include "TileRenderer.h"
#include "../renderer/RenderChunk.h"
#include "../../world/item/ItemInstance.h"

class Minecraft;

struct RenderCall {
    int itemId;
    RenderChunk chunk;
    std::string texture;
    bool isFlat;
};

class ItemInHandRenderer
{
public:
    ItemInHandRenderer(Minecraft* mc);

    void tick();

    void render(float a);
    void renderItem(Mob* player, ItemInstance* item, const LightTexture::Color& light);
    void renderScreenEffect(float a);

    void itemPlaced();
    void itemUsed();

    void onGraphicsReset();

private:
    void renderTex(float a, int tex);
    void renderWater(float a);
    void renderFire(float a);

private:
    int lastIconRendered = 0;
    int lastItemRendered = 0;
    int lastSlot = -1;
    ItemInstance item;

    Minecraft* mc;
    //ItemInstance* selectedItem;
    float height = 0;
    float oHeight = 0;
    TileRenderer tileRenderer;

    static constexpr int MaxNumRenderObjects = 512;
    RenderCall renderObjects[MaxNumRenderObjects];
};

#endif /*NET_MINECRAFT_CLIENT_RENDERER__ItemInHandRenderer_H__*/
