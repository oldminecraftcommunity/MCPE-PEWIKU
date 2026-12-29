#ifndef NET_MINECRAFT_CLIENT_RENDERER__TileRenderer_H__
#define NET_MINECRAFT_CLIENT_RENDERER__TileRenderer_H__

//package net.minecraft.client.renderer;

#include <array>
#include <optional>
#include <vector>

#include "surface/GroundBlend.h"
#include "surface/SidePainter.h"
#include "surface/SidePattern.h"
#include "surface/SideVertex.h"
#include "surface/TileSprite.h"

class ColdMap;
class Tile;
class FenceTile;
class FenceGateTile;
class ThinFenceTile;
class StairTile;
class LevelSource;
class Material;

class TileRenderer
{
public:
    // The light of the darker sides of an icon
    static constexpr float GuiSouthShade = 0.5f, GuiWestShade = 0.73f;

    TileRenderer(LevelSource* level = nullptr);
    // For a chunk of the world. coldMap: see SurfacePainter; isGroundBlending: grounds spread over each other
    TileRenderer(LevelSource* level, ColdMap* coldMap, bool isGroundBlending);

    // Quads that lie over the sides of the blocks of a chunk
    const std::vector<SideVertex>& getCovers() const { return covers; }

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
    using Corner = SideCorner;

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
    // tex: the number of the picture
    void tesselateSide(int tex, const Corner* corners);
    // tone: for red, green and blue
    void putSide(const TileSprite& sprite, const Corner* corners, const std::array<float, 3>& tone = {1, 1, 1});
    // Of a chunk: glass that goes to these sides, without frames between its blocks
    void tesselateGlassPane(ThinFenceTile& tt, int x, int y, int z, bool n, bool s, bool w, bool e);
    void addCovers(Tile* tt, int x, int y, int z, int face);
    // Of a whole side
    void tesselateCover(const TileSprite& sprite, const Corner* corners);
    void turnTexture(Tile* tt, float x, float y, float z, int face, Corner* corners);

    LevelSource* level;
    // What the vertices are drawn with
    TileSprite::Texture texture;
    int fixedTexture;
    bool xFlipTexture;
    bool noCulling;

    // The side that lightSide was called for. Not lit: its vertices take the current colour and light
    bool isSideLit;
    const Tile* sideTile;
    int sideX, sideY, sideZ, sideFace;
    SidePainter sidePainter;

    // Of a chunk only
    std::optional<SidePattern> sidePattern;
    bool isSideInParts;
    std::optional<GroundBlend> groundBlend;
    // The one that renderFace adds in place of the side
    const GroundBlend::Cover* cover;
    std::vector<GroundBlend::Piece> pieces;
    std::vector<SideVertex> covers;
};

#endif /*NET_MINECRAFT_CLIENT_RENDERER__TileRenderer_H__*/
