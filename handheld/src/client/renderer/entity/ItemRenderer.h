#ifndef NET_MINECRAFT_CLIENT_RENDERER_ENTITY__ItemRenderer_H__
#define NET_MINECRAFT_CLIENT_RENDERER_ENTITY__ItemRenderer_H__

//package net.minecraft.client.renderer.entity;

#include "EntityRenderer.h"
#include "../../../util/Random.h"
#include <vector>

class Entity;
class ItemInstance;
class Textures;
class Tesselator;
class TileRenderer;

class ItemRenderer : public EntityRenderer
{
public:
    ItemRenderer();

    void render(Entity* itemEntity_, float x, float y, float z, float rot, float a) override;

    // An icon in the interface. The light goes from 0 to 1.
    struct GuiItem {
        GuiItem(const ItemInstance* item, float x, float y, float size = 16, float light = 1)
            : item(item), x(x), y(y), size(size), light(light) {}

        const ItemInstance* item;
        float x, y, size, light;
    };
    // Blocks are cubes, everything else is a picture. The icons must not overlap.
    static void renderGuiItems(Textures* textures, const std::vector<GuiItem>& items);
    static void
    renderGuiItem(Textures* textures, const ItemInstance* item, float x, float y, float size = 16, float light = 1);
    static void renderGuiItemDecorations(const ItemInstance* item, float x, float y, float light = 1);

    static void teardown_static();

private:
    static void addGuiItem(const GuiItem& gui);
    static void fillRect(Tesselator& t, float x, float y, float w, float h, int c);
    static TileRenderer* tileRenderer;
    Random random;
};

#endif /*NET_MINECRAFT_CLIENT_RENDERER_ENTITY__ItemRenderer_H__*/
