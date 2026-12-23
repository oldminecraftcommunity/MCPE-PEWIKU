#ifndef NET_MINECRAFT_CLIENT_RENDERER__TileRenderer_H__
#define NET_MINECRAFT_CLIENT_RENDERER__TileRenderer_H__

//package net.minecraft.client.renderer;

#include "SideLight.h"

class Tile;
class FenceTile;
class FenceGateTile;
class ThinFenceTile;
class StairTile;
class LevelSource;
class Material;
class SurfaceTint;

class TileRenderer
{
public:
    struct Corner {
        float x, y, z;
        float u, v;
    };

    // Puts out a side from its four corners in order, each with its own light, shade and colour
    static void tesselateSide(const Corner* corners, const SideLight::Point* points, const float colors[4][3]);

    // The light of the darker sides of an icon
    static constexpr float GuiSouthShade = 0.5f, GuiWestShade = 0.73f;

    TileRenderer(LevelSource* level = nullptr);

    void tesselateInWorld(Tile* tile, int x, int y, int z, int fixedTexture);
    bool tesselateInWorld(Tile* tt, int x, int y, int z);
    void tesselateInWorldNoCulling(Tile* tile, int x, int y, int z);

    bool tesselateTorchInWorld(Tile* tt, int x, int y, int z);
    bool tesselateFireInWorld(Tile* tt, int x, int y, int z);
    bool tesselateLadderInWorld(Tile* tt, int x, int y, int z);
    bool tesselateCactusInWorld(Tile* tt, int x, int y, int z);
    bool tesselateCrossInWorld(Tile* tt, int x, int y, int z);
    bool tesselateStemInWorld(Tile* _tt, int x, int y, int z);
    bool tesselateWaterInWorld(Tile* tt, int x, int y, int z);
    bool tesselateStairsInWorld(StairTile* tt, int x, int y, int z);
    bool tesselateDoorInWorld(Tile* tt, int x, int y, int z);
    bool tesselateFenceInWorld(FenceTile* tt, int x, int y, int z);
    bool tesselateThinFenceInWorld(ThinFenceTile* tt, int x, int y, int z);
    bool tesselateFenceGateInWorld(FenceGateTile* tt, int x, int y, int z);
    bool tesselateBedInWorld(Tile* tt, int x, int y, int z);
    bool tesselateRowInWorld(Tile* tt, int x, int y, int z);

    void tesselateTorch(Tile* tt, float x, float y, float z, float xxa, float zza);
    void tesselateCrossTexture(Tile* tt, int data, float x, float y, float z);
    void tesselateStemTexture(Tile* tt, int data, float h, float x, float y, float z);
    void tesselateStemDirTexture(Tile* tt, int data, int dir, float h, float x, float y, float z);
    void tesselateRowTexture(Tile* tt, int data, float x, float y, float z);

    void renderBlock(Tile* tt, LevelSource* level, int x, int y, int z);

    /*public*/
    bool tesselateBlockInWorld(Tile* tt, int x, int y, int z);

    void renderFaceDown(Tile* tt, float x, float y, float z, int tex);
    void renderFaceUp(Tile* tt, float x, float y, float z, int tex);
    void renderNorth(Tile* tt, float x, float y, float z, int tex);
    void renderSouth(Tile* tt, float x, float y, float z, int tex);
    void renderWest(Tile* tt, float x, float y, float z, int tex);
    void renderEast(Tile* tt, float x, float y, float z, int tex);

    void renderTile(Tile* tile, int data);
    // Adds the sides of the tile that an icon shows to the open batch. See Tesselator::tilt
    void renderGuiTile(Tile* tile, int data, float light, float alpha);

    static bool canRender(int renderShape);

private:
    float getWaterHeight(int x, int y, int z, const Material* m);
    // False for a side to glass that has water or a solid block behind it: the glass would look tinted
    bool isLiquidSideSeen(int x, int y, int z, int face);
    // Narrows the part of a liquid's side that shows to what the block next to it leaves open.
    // The side of that block lies in the same plane.
    void cutLiquidSide(int x, int y, int z, int face, float& bottom, float& top);
    void renderGuiBox(Tile* tile, int data, float light, float alpha, float zOffset = 0);

    // For what is drawn without sides: the light of the cell and the colour of the tile
    void lightTile(Tile* tt, int x, int y, int z);
    // For the next renderFace or tesselateSide. depth: where the side lies in its cell, 1 at the border
    // that it faces
    void lightSide(Tile* tt, int x, int y, int z, int face, float depth, int color);
    void renderFace(Tile* tt, float x, float y, float z, int face, int tex);
    void tesselateSide(const Corner* corners);
    void turnTexture(Tile* tt, float x, float y, float z, int face, int tex, Corner* corners);

    LevelSource* level;
    int fixedTexture;
    bool xFlipTexture;
    bool noCulling;

    // The side that lightSide was called for. Not smooth: its vertices take the current colour and light
    bool isSideSmooth;
    float sideColor[3];
    SurfaceTint* sideTint;
    SideLight sideLight;
};

#endif /*NET_MINECRAFT_CLIENT_RENDERER__TileRenderer_H__*/
