#ifndef NET_MINECRAFT_CLIENT_RENDERER__SideLight_H__
#define NET_MINECRAFT_CLIENT_RENDERER__SideLight_H__

#include "../../world/level/CellLight.h"

class LevelSource;
class Tile;

// The smooth light on a side of a tile and the shade that the blocks around cast on it. Both are calculated
// at the corners of the cell and blended between them, so sides in one plane meet without a seam.
class SideLight
{
public:
    struct Point {
        float shade; // 1: none
        CellLight light;
    };

    // Before calculate(): no light and no shade
    SideLight();

    // By side: the axis it faces along, then the two axes it lies in; 0 is x, 1 is y, 2 is z
    static const int Axes[6][3];

    // depth: where the side lies in its cell, 1 at the border that it faces
    void calculate(LevelSource* level, Tile* tile, int x, int y, int z, int face, float depth);
    // The same light everywhere, and no shade
    void setEven(const CellLight& light);

    Point at(float x, float y, float z) const;

private:
    static constexpr int Layers = 2; // The cell of the tile, the one in front of the side

    void calculateLight(LevelSource* level, Tile* tile, const int cells[Layers][3][3], float depth);
    void calculateShade(LevelSource* level, Tile* tile, const int cells[Layers][3][3], float depth);
    void getCell(int layer, int i, int j, int* position) const;

    int face;
    int cell[3];
    // Along the two axes of the side
    Point corners[2][2];
};

#endif /*NET_MINECRAFT_CLIENT_RENDERER__SideLight_H__*/
