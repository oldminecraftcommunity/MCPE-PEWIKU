#include "SidePattern.h"

#include <algorithm>
#include <cmath>

#include "PlaceHash.h"
#include "TerrainAtlas.h"
#include "../SideLight.h"
#include "../../../util/Mth.h"
#include "../../../world/Facing.h"
#include "../../../world/level/LevelSource.h"
#include "../../../world/level/tile/ThinFenceTile.h"
#include "../../../world/level/tile/Tile.h"

using TerrainAtlas::TileSize;

namespace {

constexpr int Bricks = 7, StoneBricks = 3 * 16 + 6, Boards = 4;

struct Tone {
    // The share of the darkest, of the darker and of the usual ones, and their light: the least and how much more
    float darkest, darker;
    float lights[3][2];
    // How far it goes from the yellow to the blue
    float warmth;
};

const Tone& getTone(int picture) {
    static constexpr Tone Brick = {0.14f, 0.34f, {{0.73f, 0.10f}, {0.86f, 0.06f}, {0.94f, 0.06f}}, 0.10f};
    static constexpr Tone Stone = {0, 0.25f, {{}, {0.86f, 0.05f}, {0.93f, 0.07f}}, 0.03f};
    static constexpr Tone Board = {0, 0.3f, {{}, {0.86f, 0.06f}, {0.93f, 0.07f}}, 0.10f};
    return picture == Bricks ? Brick : picture == StoneBricks ? Stone : Board;
}

} // namespace

bool SidePattern::isInParts(const Tile* tile, int picture) {
    return tile == Tile::glass || picture == Bricks || picture == StoneBricks || picture == Boards;
}

const std::vector<SidePattern::Part>&
SidePattern::getParts(const Tile* tile, int x, int y, int z, int face, const SidePicture& picture) {
    parts.clear();
    if (tile != Tile::glass) {
        addBricks(face, picture);
        return parts;
    }
    const auto isGlass = [&](int x, int y, int z) { return level->getTile(x, y, z) == Tile::glass->id; };
    addGlass(getPlaceHash(x, y, z, face / 2), [&](int right, int down) {
        const Step step = getStep(picture, right, down);
        const int nx = x + step.x, ny = y + step.y, nz = z + step.z;
        return isGlass(nx, ny, nz) &&
               !isGlass(nx + Facing::STEP_X[face], ny + Facing::STEP_Y[face], nz + Facing::STEP_Z[face]);
    });
    return parts;
}

const std::vector<SidePattern::Part>&
SidePattern::getPane(ThinFenceTile& tile, int x, int y, int z, const SidePicture& picture, int left, int right) {
    // The sides to which a pane goes
    const auto getSides = [&](int y) {
        int sides = 0;
        for (int face = Facing::NORTH; face <= Facing::EAST; ++face)
            sides |= tile.attachsTo(level->getTile(x + Facing::STEP_X[face], y, z + Facing::STEP_Z[face])) << face;
        return sides;
    };

    parts.clear();
    addGlass(getPlaceHash(x, y, z), [&](int right, int down) {
        const Step step = getStep(picture, right, down);
        const int other = level->getTile(x + step.x, y + step.y, z + step.z);
        if (right != 0) return other == tile.id || other == Tile::glass->id;
        return other == tile.id && getSides(y) == getSides(y + step.y);
    });
    for (Part& part : parts) {
        part.pixels.left = (std::max)(part.pixels.left, left);
        part.pixels.right = (std::min)(part.pixels.right, right);
    }
    return parts;
}

SidePattern::Step SidePattern::getStep(const SidePicture& picture, int right, int down) {
    constexpr float Middle = TileSize / 2;
    const Vec3 from = picture.getPlace(Middle, Middle);
    const Vec3 to = picture.getPlace(Middle + right * TileSize, Middle + down * TileSize);
    return {Mth::floor(to.x - from.x + 0.5f), Mth::floor(to.y - from.y + 0.5f), Mth::floor(to.z - from.z + 0.5f)};
}

template <class Joins> void SidePattern::addGlass(float chance, const Joins& joins) {
    // The frame is a pixel wide
    constexpr int End = TileSize, Last = TileSize - 1;
    const bool left = joins(-1, 0), right = joins(1, 0), up = joins(0, -1), down = joins(0, 1);

    // The streaks are only here and there in a large pane
    if (chance < 0.3f || !(left || right || up || down)) parts.push_back({{1, 1, Last, Last}});
    if (!left) parts.push_back({{0, 0, 1, End}});
    if (!right) parts.push_back({{Last, 0, End, End}});
    if (!up) parts.push_back({{0, 0, End, 1}});
    if (!down) parts.push_back({{0, Last, End, End}});
    // Around a corner that the pane leaves open
    if (left && up && !joins(-1, -1)) parts.push_back({{0, 0, 1, 1}});
    if (right && up && !joins(1, -1)) parts.push_back({{Last, 0, End, 1}});
    if (left && down && !joins(-1, 1)) parts.push_back({{0, Last, 1, End}});
    if (right && down && !joins(1, 1)) parts.push_back({{Last, Last, End, End}});
}

void SidePattern::addBricks(int face, const SidePicture& picture) {
    const int tile = picture.getTile();
    const Tone& tone = getTone(tile);
    // All parts are equal squares, so that their corners meet. A brick is made of several, also of those of the next block
    const int size = tile == StoneBricks ? 8 : 4;
    const int length = tile == StoneBricks ? 16 : 8;

    for (int top = 0; top < TileSize; top += size)
        for (int left = 0; left < TileSize; left += size) {
            const int row = top / size;
            float middle = left + size / 2.0f;
            if (tile != Boards) {
                // The bricks of each second row begin in the middle of those of the others
                const int shift = (tile == Bricks) == (row % 2 == 0) ? length / 2 : 0;
                middle = std::floor((left + shift) / static_cast<float>(length)) * length - shift + length / 2.0f;
            }
            const Vec3 place = picture.getPlace(middle, top + size / 2.0f);
            int brick[3] = {
                Mth::floor(place.x * TileSize + 0.5f), Mth::floor(place.y * TileSize + 0.5f),
                Mth::floor(place.z * TileSize + 0.5f)
            };
            if (tile == Boards) {
                // Two blocks long, each row begins at a place of its own
                constexpr int BoardLength = 2 * TileSize;
                const Vec3 next = picture.getPlace(middle + 1, top + size / 2.0f);
                const int along = next.x != place.x ? 0 : next.y != place.y ? 1 : 2;
                int line[3] = {brick[0], brick[1], brick[2]};
                line[along] = 0;
                const int shift = static_cast<int>(getPlaceHash(line[0], line[1], line[2]) * BoardLength);
                brick[along] = Mth::floor((brick[along] + shift) / static_cast<float>(BoardLength));
            }

            const int axis = SideLight::Axes[face][0];
            const auto getHash = [&](int number) {
                return getPlaceHash(brick[0], brick[1], brick[2], 1 + number * 3 + axis);
            };
            const float pick = getHash(0);
            const float* light = tone.lights[pick < tone.darkest ? 0 : pick < tone.darker ? 1 : 2];
            const float red = light[0] + light[1] * getHash(1), warmth = tone.warmth * getHash(2);
            parts.push_back(
                {{left, top, left + size, top + size}, {red, red * (1 - 0.6f * warmth), red * (1 - warmth)}}
            );
        }
}
