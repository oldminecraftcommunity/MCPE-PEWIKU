#include "GroundBlend.h"

#include <algorithm>
#include <cmath>

#include "TerrainAtlas.h"
#include "../SideLight.h"
#include "../../../util/Mth.h"
#include "../../../world/Facing.h"
#include "../../../world/level/LevelSource.h"
#include "../../../world/level/tile/Tile.h"

namespace {

// Each spreads over those before it
enum Ground { NoGround = -1, Rock, Gravel, Sand, Dirt, Grass, Snow, GroundCount };

// In blocks
constexpr int MaxReach = 3;
constexpr float SnowReach = 2.5f, GroundReach = 1.5f;

int getGround(const Tile* tile, int face) {
    static const std::array<signed char, Tile::NUM_BLOCK_TYPES> grounds = [] {
        std::array<signed char, Tile::NUM_BLOCK_TYPES> result;
        result.fill(NoGround);
        // Not the ores: they have to be seen
        for (const Tile* rock : {Tile::rock, Tile::sandStone, Tile::clay})
            result[rock->id] = Rock;
        result[Tile::gravel->id] = Gravel;
        result[Tile::sand->id] = Sand;
        result[Tile::dirt->id] = Dirt;
        result[Tile::grass->id] = Grass;
        result[Tile::snow->id] = Snow;
        return result;
    }();
    if (!tile) return NoGround;
    const int ground = grounds[tile->id];
    if (face == Facing::UP) return ground;
    // From the side grass is dirt, and snow only lies on top
    return ground == Grass ? Dirt : ground == Snow ? NoGround : ground;
}

bool isOpaque(int tile) {
    return Tile::tiles[tile] && Tile::tiles[tile]->isOpaque();
}

// The shares of a ground come from all of its blocks around. A block covers all of a side at its border, and nothing
// where its reach ends.
struct Falloff {
    Falloff(float reach, bool isSnow) {
        for (int i = -MaxReach; i <= MaxReach; ++i)
            for (int j = -MaxReach; j <= MaxReach; ++j)
                for (int a = 0; a <= GroundBlend::Parts; ++a)
                    for (int b = 0; b <= GroundBlend::Parts; ++b) {
                        const float dx = getDistance(a / (float)GroundBlend::Parts, i);
                        const float dy = getDistance(b / (float)GroundBlend::Parts, j);
                        const float left = (std::max)(1 - std::sqrt(dx * dx + dy * dy) / reach, 0.0f);
                        const float share = left * left;
                        parts[i + MaxReach][j + MaxReach][a][b] =
                            isSnow ? -std::log((std::max)(1 - share, 0.0001f)) : share * share * share * share;
                    }
    }

    // Snow of many blocks lies thicker than of one. For other grounds the nearest block counts for the most: a small
    // spot of the one below stays in sight.
    static float getShare(float sum, bool isSnow) {
        return isSnow ? 1 - std::exp(-sum) : (std::min)(std::sqrt(std::sqrt(sum)), 1.0f);
    }

    // By the place of the block from that of the side
    GroundBlend::Shares parts[2 * MaxReach + 1][2 * MaxReach + 1];

private:
    // From a point to the block from `start` to `start + 1`
    static float getDistance(float point, int start) { return (std::max)({start - point, 0.0f, point - (start + 1)}); }
};

GroundBlend::Shares makeShares(float share) {
    GroundBlend::Shares shares;
    for (auto& line : shares)
        line.fill(share);
    return shares;
}

void openMiddle(GroundBlend::Shares& shares) {
    for (int a = 0; a <= GroundBlend::Parts; ++a)
        for (int b = 0; b <= GroundBlend::Parts; ++b) {
            const float dx = a / (float)GroundBlend::Parts - 0.5f, dy = b / (float)GroundBlend::Parts - 0.5f;
            shares[a][b] *= Mth::smoothStep((std::sqrt(dx * dx + dy * dy) - 0.1f) / 0.4f);
        }
}

float getLargest(const GroundBlend::Shares& shares) {
    float largest = 0;
    for (const auto& line : shares)
        largest = (std::max)(largest, *std::ranges::max_element(line));
    return largest;
}

} // namespace

const std::vector<GroundBlend::Cover>& GroundBlend::getCovers(Tile* tile, int x, int y, int z, int face) {
    if (face == Facing::UP) return getTopCovers(tile, x, y, z);

    covers.clear();
    const int own = getGround(tile, face);
    if (own == NoGround) return covers;
    if (isSpreading) addSpread(covers, own, x, y, z, face);
    if (face != Facing::DOWN) addFringes(tile, x, y, z, face);
    return covers;
}

const std::vector<GroundBlend::Cover>& GroundBlend::getTopCovers(const Tile* tile, int x, int y, int z) {
    if (x == topX && y == topY && z == topZ) return topCovers;
    topX = x;
    topY = y;
    topZ = z;

    topCovers.clear();
    const int own = getGround(tile, Facing::UP);
    const int above = level->getTile(x, y + 1, z);
    if (isSpreading && own != NoGround && above != Tile::topSnow->id && !isOpaque(above))
        addSpread(topCovers, own, x, y, z, Facing::UP);
    return topCovers;
}

int GroundBlend::getGroundAt(int x, int y, int z, int face) const {
    const int front = level->getTile(x + Facing::STEP_X[face], y + Facing::STEP_Y[face], z + Facing::STEP_Z[face]);
    if (face == Facing::UP && front == Tile::topSnow->id) return Snow;
    const int ground = getGround(Tile::tiles[level->getTile(x, y, z)], face);
    return ground == NoGround || isOpaque(front) ? NoGround : ground;
}

void GroundBlend::addSpread(std::vector<Cover>& to, int own, int x, int y, int z, int face) const {
    static const Falloff snowFalloff(SnowReach, true), groundFalloff(GroundReach, false);
    Tile* const tiles[GroundCount] = {nullptr, Tile::gravel, Tile::sand, Tile::dirt, Tile::grass, Tile::snow};

    const int* axes = SideLight::Axes[face];
    const int reach = face == Facing::UP ? MaxReach : MaxReach - 1;
    std::array<Shares, GroundCount> sums;
    std::array<bool, GroundCount> isNear{};
    int nextGrounds = 0;
    for (int i = -reach; i <= reach; ++i)
        for (int j = -reach; j <= reach; ++j) {
            if (i == 0 && j == 0) continue;
            int cell[3] = {x, y, z};
            cell[axes[1]] += i;
            cell[axes[2]] += j;
            const int ground = getGroundAt(cell[0], cell[1], cell[2], face);
            if (ground <= own) continue;
            if (!isNear[ground]) {
                isNear[ground] = true;
                sums[ground] = makeShares(0);
            }
            if (ground != Snow && std::abs(i) + std::abs(j) == 1) ++nextGrounds;
            const Shares& part = (ground == Snow ? snowFalloff : groundFalloff).parts[i + MaxReach][j + MaxReach];
            for (int a = 0; a <= Parts; ++a)
                for (int b = 0; b <= Parts; ++b)
                    sums[ground][a][b] += part[a][b];
        }

    for (int ground = own + 1; ground < GroundCount; ++ground) {
        if (!isNear[ground]) continue;
        Cover cover = {tiles[ground], tiles[ground]->getTexture(face, 0), false, {}};
        if (ground != Snow || !makeDrift(x, y, z, cover.shares))
            for (int a = 0; a <= Parts; ++a)
                for (int b = 0; b <= Parts; ++b)
                    cover.shares[a][b] = Falloff::getShare(sums[ground][a][b], ground == Snow);
        // A single block shows as a round spot
        if (ground != Snow && nextGrounds == 4) openMiddle(cover.shares);
        to.push_back(cover);
    }
}

bool GroundBlend::makeDrift(int x, int y, int z, Shares& shares) const {
    const int west = getGroundAt(x - 1, y, z, Facing::UP), east = getGroundAt(x + 1, y, z, Facing::UP);
    const int north = getGroundAt(x, y, z - 1, Facing::UP), south = getGroundAt(x, y, z + 1, Facing::UP);
    if ((west == Snow) == (east == Snow) || (north == Snow) == (south == Snow)) return false;
    // The ground does not go on past the two other sides
    if ((west == Snow ? east : west) != NoGround || (north == Snow ? south : north) != NoGround) return false;

    // Snow lies round the corner between its two sides
    const float cornerX = west == Snow ? 0.0f : 1.0f, cornerZ = north == Snow ? 0.0f : 1.0f;
    for (int a = 0; a <= Parts; ++a)
        for (int b = 0; b <= Parts; ++b) {
            const float dx = a / (float)Parts - cornerX, dz = b / (float)Parts - cornerZ;
            shares[a][b] = 1 - Mth::smoothStep(std::sqrt(dx * dx + dz * dz) - 0.5f);
        }
    return true;
}

void GroundBlend::addFringes(Tile* tile, int x, int y, int z, int face) {
    const bool isGrass = tile == Tile::grass;
    if (isGrass) {
        // Under snow it has another picture, with a fringe of snow
        if (tile->getTexture(level, x, y, z, face) != TerrainAtlas::GrassSide) return;
        covers.push_back({Tile::grass, TerrainAtlas::GrassFringe, true, makeShares(1)});
    }
    for (const Cover& top : getTopCovers(tile, x, y, z)) {
        const bool isSnow = top.tile == Tile::snow;
        if (top.tile != Tile::grass && !(isSnow && isGrass)) continue;
        Cover fringe = {top.tile, isSnow ? TerrainAtlas::SnowFringe : TerrainAtlas::GrassFringe, true, {}};
        for (int along = 0; along <= Parts; ++along) {
            float share = 0;
            switch (face) {
            case Facing::NORTH: share = top.shares[along][0]; break;
            case Facing::SOUTH: share = top.shares[along][Parts]; break;
            case Facing::WEST: share = top.shares[0][along]; break;
            case Facing::EAST: share = top.shares[Parts][along]; break;
            }
            fringe.shares[along].fill(share);
        }
        if (getLargest(fringe.shares) > 0) covers.push_back(fringe);
    }
}

void GroundBlend::cut(const Shares& shares, std::vector<Piece>& pieces) {
    constexpr float Visible = 0.01f, Tolerance = 0.03f;

    pieces.clear();
    std::vector<Piece> rest = {{0, 0, Parts, Parts}};
    while (!rest.empty()) {
        const Piece piece = rest.back();
        rest.pop_back();

        // How far the shares are from a straight line across the piece, along each axis
        float largest = 0, bendI = 0, bendJ = 0;
        for (int i = piece.i0; i <= piece.i1; ++i)
            for (int j = piece.j0; j <= piece.j1; ++j) {
                const float share = shares[i][j];
                largest = (std::max)(largest, share);
                const float alongI = (i - piece.i0) / (float)(piece.i1 - piece.i0);
                const float alongJ = (j - piece.j0) / (float)(piece.j1 - piece.j0);
                bendI =
                    (std::max)(bendI, std::fabs(share - Mth::lerp(shares[piece.i0][j], shares[piece.i1][j], alongI)));
                bendJ =
                    (std::max)(bendJ, std::fabs(share - Mth::lerp(shares[i][piece.j0], shares[i][piece.j1], alongJ)));
            }
        if (largest < Visible) continue;
        // A piece of one part has no bend
        if ((std::max)(bendI, bendJ) <= Tolerance) {
            pieces.push_back(piece);
        } else if (bendI >= bendJ) {
            const int middle = (piece.i0 + piece.i1) / 2;
            rest.push_back({piece.i0, piece.j0, middle, piece.j1});
            rest.push_back({middle, piece.j0, piece.i1, piece.j1});
        } else {
            const int middle = (piece.j0 + piece.j1) / 2;
            rest.push_back({piece.i0, piece.j0, piece.i1, middle});
            rest.push_back({piece.i0, middle, piece.i1, piece.j1});
        }
    }
}
