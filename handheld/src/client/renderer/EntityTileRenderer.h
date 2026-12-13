#ifndef NET_MINECRAFT_CLIENT_RENDERER__EntityTileRenderer_H__
#define NET_MINECRAFT_CLIENT_RENDERER__EntityTileRenderer_H__

//package net.minecraft.client.renderer;

#include "../../world/level/tile/entity/ChestTileEntity.h"
#include "tileentity/TileEntityRenderDispatcher.h"

// Draws a chest that stands in no world: in a hand, on the ground or in the interface
class EntityTileRenderer
{
public:
    static EntityTileRenderer* instance;

    // The middle of the model is at 0, 0, 0. The light goes from 0 to 1
    void render(float light);
    // Adds the chest to the open batch of icons with the texture ChestRenderer::Texture
    void addIcon(float light, float alpha);

private:
    ChestTileEntity chest;
};

#endif /*NET_MINECRAFT_CLIENT_RENDERER__EntityTileRenderer_H__*/
