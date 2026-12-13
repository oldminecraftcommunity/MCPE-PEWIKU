#ifndef NET_MINECRAFT_CLIENT_RENDERER__TileRenderer_H__
#define NET_MINECRAFT_CLIENT_RENDERER__TileRenderer_H__

//package net.minecraft.client.renderer;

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
	static const float GuiSouthShade, GuiWestShade;

    TileRenderer(LevelSource* level = 0);

    void tesselateInWorld(Tile* tile, int x, int y, int z, int fixedTexture);
    bool tesselateInWorld(Tile* tt, int x, int y, int z);
	void tesselateInWorldNoCulling(Tile* tile, int x, int y, int z);

	bool tesselateTorchInWorld(Tile* tt, int x, int y, int z);
    bool tesselateLadderInWorld(Tile* tt, int x, int y, int z);
    bool tesselateCactusInWorld(Tile* tt, int x, int y, int z);
    bool tesselateCactusInWorld(Tile* tt, int x, int y, int z, float r, float g, float b);
	bool tesselateCrossInWorld(Tile* tt, int x, int y, int z);
	bool tesselateStemInWorld(Tile* _tt, int x, int y, int z);
	bool tesselateWaterInWorld(Tile* tt, int x, int y, int z);
	bool tesselateStairsInWorld(StairTile* tt, int x, int y, int z);
	bool tesselateDoorInWorld(Tile* tt, int x, int y, int z);
	bool tesselateFenceInWorld(FenceTile* tt, int x, int y, int z);
	bool tesselateThinFenceInWorld(ThinFenceTile* tt, int x, int y, int z);
	bool tesselateFenceGateInWorld(FenceGateTile* tt, int x, int y, int z);
	bool tesselateBedInWorld(Tile *tt, int x, int y, int z);
	bool tesselateRowInWorld(Tile* tt, int x, int y, int z);

    void tesselateTorch(Tile* tt, float x, float y, float z, float xxa, float zza);
	void tesselateCrossTexture(Tile* tt, int data, float x, float y, float z);
	void tesselateStemTexture(Tile* tt, int data, float h, float x, float y, float z);
	void tesselateStemDirTexture(Tile* tt, int data, int dir, float h, float x, float y, float z);
	void tesselateRowTexture(Tile* tt, int data, float x, float y, float z);

    void renderBlock(Tile* tt, LevelSource* level, int x, int y, int z);

    /*public*/
	bool tesselateBlockInWorld(Tile* tt, int x, int y, int z);
    bool tesselateBlockInWorld(Tile* tt, int x, int y, int z, float r, float g, float b);
	bool tesselateBlockInWorldWithAmbienceOcclusion(Tile* tt, int x, int y, int z, float r, float g, float b);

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
	struct AoCorner {
		float x, y, z;
		float u, v;
	};

    float getWaterHeight(int x, int y, int z, const Material* m);
	// Narrows the part of a liquid's side that shows to what the block next to it leaves open.
	// The side of that block lies in the same plane.
	void cutLiquidSide(int x, int y, int z, int face, float& bottom, float& top);
	void renderGuiBox(Tile* tile, int data, float light, float alpha, float zOffset = 0);

	float cellLight(Tile* tt, int x, int y, int z);
	// Takes the smooth light for a side of the tile at x, y, z. isInside: some of the side lies
	// deeper than the border of the cell.
	void lightSide(Tile* tt, int x, int y, int z, int face, bool isInside, float r, float g, float b);
	float sideLight(const AoCorner& corner) const;
	// Puts out a side from its four corners in order
	void tesselateSide(const AoCorner* corners);

    LevelSource* level;
	int fixedTexture;
	bool xFlipTexture;
	bool noCulling;

	bool applyAmbienceOcclusion;
	// The side that lightSide was called for
	struct {
		int face;
		bool isInside;
		int cell[3];
		float color[3];
		// At the corners of the cell's side: in the cell or in front of it, then along the axes of the side
		float light[2][2][2];
	} side;
};


#endif /*NET_MINECRAFT_CLIENT_RENDERER__TileRenderer_H__*/
