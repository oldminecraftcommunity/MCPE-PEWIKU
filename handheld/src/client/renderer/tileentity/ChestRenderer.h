#ifndef NET_MINECRAFT_CLIENT_RENDERER_TILEENTITY__ChestRenderer_H__
#define NET_MINECRAFT_CLIENT_RENDERER_TILEENTITY__ChestRenderer_H__

//package net.minecraft.client.renderer.tileentity;

#include "TileEntityRenderer.h"
#include "../../model/ChestModel.h"
#include "../../model/LargeChestModel.h"

class ChestTileEntity;

class ChestRenderer: public TileEntityRenderer
{
public:
    // The texture of a single chest
    static constexpr const char* Texture = "item/chest/normal.png";

    void render( TileEntity* entity, float x, float y, float z, float a ) override;
    // Adds a closed chest to the open batch. See Tesselator::tilt
    void addIcon( float light, float alpha ) const;

private:
    // With the light and the shade of the blocks around, as the sides of a block have
    void renderSmooth( const ChestTileEntity* chest, float x, float y, float z, float lidRot, float openness ) const;

    ChestModel chestModel;
    LargeChestModel largeChestModel;
};

#endif /*NET_MINECRAFT_CLIENT_RENDERER_TILEENTITY__ChestRenderer_H__*/
