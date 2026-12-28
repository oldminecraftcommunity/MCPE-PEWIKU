#pragma once

#include <array>
#include <vector>

#include "SidePicture.h"

class LevelSource;
class ThinFenceTile;
class Tile;

// Sides that are drawn in parts: glass without frames between its blocks, bricks and boards each of a tone of its own
class SidePattern
{
public:
    struct Part {
        SidePicture::Pixels pixels;
        std::array<float, 3> tone = {1, 1, 1};
    };

    explicit SidePattern(LevelSource* level) : level(level) {}

    // picture: its number
    static bool isInParts(const Tile* tile, int picture);

    // Of a side of a tile for which isInParts is true
    const std::vector<Part>& getParts(const Tile* tile, int x, int y, int z, int face, const SidePicture& picture);
    // Of a side of a pane of glass. left and right: the columns of the picture that it shows
    const std::vector<Part>&
    getPane(ThinFenceTile& tile, int x, int y, int z, const SidePicture& picture, int left, int right);

private:
    // From a cell to the one that lies next to it in this direction of the picture
    struct Step {
        int x, y, z;
    };
    static Step getStep(const SidePicture& picture, int right, int down);

    // joins: whether the glass goes on in a direction of the picture, a bool of right and down
    template <class Joins> void addGlass(float chance, const Joins& joins);
    void addBricks(int face, const SidePicture& picture);

    LevelSource* level;
    std::vector<Part> parts;
};
