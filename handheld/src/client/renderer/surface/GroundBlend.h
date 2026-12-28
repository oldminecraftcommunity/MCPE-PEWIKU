#pragma once

#include <array>
#include <vector>

class LevelSource;
class Tile;

// Where two kinds of ground meet, one spreads over the other and thins out with the distance. Snow spreads over all
// of them, and grass hangs over the sides of the blocks that it spreads over.
class GroundBlend
{
public:
    // A side is as many parts wide and high
    static constexpr int Parts = 4;
    // At the corners of the parts, by their places along the two axes of the side, see SideLight
    using Shares = std::array<std::array<float, Parts + 1>, Parts + 1>;

    struct Cover {
        Tile* tile;
        int texture;
        // Hangs from the upper edge of the side
        bool isFringe;
        Shares shares;
    };

    // Parts from i0, j0 to i1, j1
    struct Piece {
        int i0, j0, i1, j1;
    };

    // isSpreading: false leaves only the fringe that grass has on its own sides
    GroundBlend(LevelSource* level, bool isSpreading) : level(level), isSpreading(isSpreading) {}

    // What lies over a side of the tile at x, y, z, the lowest first. Until the next call
    const std::vector<Cover>& getCovers(Tile* tile, int x, int y, int z, int face);

    // Cuts a side into few pieces, inside which the shares are about the blend of those at the corners. Leaves out
    // what is not covered.
    static void cut(const Shares& shares, std::vector<Piece>& pieces);

private:
    const std::vector<Cover>& getTopCovers(const Tile* tile, int x, int y, int z);
    void addSpread(std::vector<Cover>& to, int own, int x, int y, int z, int face) const;
    void addFringes(Tile* tile, int x, int y, int z, int face);
    int getGroundAt(int x, int y, int z, int face) const;
    // For the block at the corner of a terrace. False if it is not one
    bool makeDrift(int x, int y, int z, Shares& shares) const;

    LevelSource* level;
    bool isSpreading;

    std::vector<Cover> covers, topCovers;
    // The block of topCovers
    int topX = 0, topY = -1, topZ = 0;
};
