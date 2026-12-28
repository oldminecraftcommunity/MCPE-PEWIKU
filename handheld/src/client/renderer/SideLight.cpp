#include "SideLight.h"

#include <algorithm>
#include <cmath>

#include "../../util/Mth.h"
#include "../../world/Direction.h"
#include "../../world/Facing.h"
#include "../../world/level/CellParts.h"
#include "../../world/level/Level.h"
#include "../../world/level/tile/FenceGateTile.h"
#include "../../world/level/tile/FenceTile.h"
#include "../../world/level/tile/StairTile.h"
#include "../../world/level/tile/Tile.h"

const int SideLight::Axes[6][3] = {{1, 0, 2}, {1, 0, 2}, {2, 0, 1}, {2, 0, 1}, {0, 2, 1}, {0, 2, 1}};

namespace {

// Of a corner with blocks all around
const float FullShade = 0.8f;
const float GlassShade = 0.5f;
// How far from the side blocks still shade it. Of every block a corner sees this much to each side.
const float Reach = 0.5f;

enum Caster { NoCaster, FullCaster, GlassCaster, BoxesCaster };

Caster getCaster(Tile* tile) {
    if (!tile) return NoCaster;
    if (tile->isSolidRender()) {
        const bool isLamp = Tile::lightEmission[tile->id] > 0;
        return tile->getRenderShape() == Tile::SHAPE_BLOCK && !isLamp ? FullCaster : NoCaster;
    }
    if (tile == Tile::glass) return GlassCaster;
    if (tile == Tile::stoneSlabHalf || tile == Tile::farmland || tile == Tile::topSnow || tile == Tile::trapdoor ||
        tile == Tile::chest || tile == Tile::bed || tile == Tile::cactus || tile == Tile::sign ||
        tile == Tile::wallSign)
        return BoxesCaster;
    switch (tile->getRenderShape()) {
    case Tile::SHAPE_STAIRS:
    case Tile::SHAPE_DOOR:
    case Tile::SHAPE_FENCE:
    case Tile::SHAPE_FENCE_GATE: return BoxesCaster;
    default: return NoCaster;
    }
}

// Posts and bars are too thin for the calculation: they would shade each other all over
bool isThin(Tile* tile) {
    return tile == Tile::fence || tile == Tile::fenceGate || tile == Tile::sign || tile == Tile::wallSign;
}

struct Box {
    float from[3], to[3];
};

// What a block fills of its cell, for the shade around it
class Boxes
{
public:
    Boxes(LevelSource* level, Tile* tile, int x, int y, int z) : count(0) {
        if (tile == Tile::bed) {
            add(0, 3, 0, 16, 9, 16);
        } else if (tile == Tile::chest) {
            add(1, 0, 1, 15, 14, 15);
        } else if (tile == Tile::cactus) {
            add(1, 0, 1, 15, 16, 15);
        } else if (tile == Tile::fence) {
            FenceTile* fence = (FenceTile*)tile;
            add(6, 0, 6, 10, 16, 10);
            const bool west = fence->connectsTo(level, x - 1, y, z), east = fence->connectsTo(level, x + 1, y, z);
            const bool north = fence->connectsTo(level, x, y, z - 1), south = fence->connectsTo(level, x, y, z + 1);
            if (west || east) add(west ? 0.f : 6, 0, 7, east ? 16.f : 10, 15, 9);
            if (north || south) add(7, 0, north ? 0.f : 6, 9, 15, south ? 16.f : 10);
        } else if (tile == Tile::fenceGate) {
            addGate(level->getData(x, y, z));
        } else if (tile->getRenderShape() == Tile::SHAPE_STAIRS) {
            const ShapeKeeper keeper(tile);
            StairTile* stairs = (StairTile*)tile;
            stairs->setBaseShape(level, x, y, z);
            addShape(tile);
            const bool checkInnerPiece = stairs->setStepShape(level, x, y, z);
            addShape(tile);
            if (checkInnerPiece && stairs->setInnerPieceShape(level, x, y, z)) addShape(tile);
        } else {
            const ShapeKeeper keeper(tile);
            tile->updateShape(level, x, y, z);
            addShape(tile);
        }
    }

    const Box* begin() const { return boxes; }
    const Box* end() const { return boxes + count; }

private:
    // The tile that is being drawn can be the same one
    struct ShapeKeeper {
        explicit ShapeKeeper(Tile* tile)
            : tile(tile), x0(tile->xx0), y0(tile->yy0), z0(tile->zz0), x1(tile->xx1), y1(tile->yy1), z1(tile->zz1) {}
        ~ShapeKeeper() { tile->Tile::setShape(x0, y0, z0, x1, y1, z1); }

        Tile* tile;
        const float x0, y0, z0, x1, y1, z1;
    };

    void add(float x0, float y0, float z0, float x1, float y1, float z1) {
        const Box box = {{x0 / 16, y0 / 16, z0 / 16}, {x1 / 16, y1 / 16, z1 / 16}};
        boxes[count++] = box;
    }

    void addShape(Tile* tile) {
        const Box box = {{tile->xx0, tile->yy0, tile->zz0}, {tile->xx1, tile->yy1, tile->zz1}};
        boxes[count++] = box;
    }

    void addGate(int data) {
        const int direction = FenceGateTile::getDirection(data);
        const bool isAlongZ = direction == Direction::EAST || direction == Direction::WEST;
        if (!FenceGateTile::isOpen(data)) {
            if (isAlongZ)
                add(7, 0, 0, 9, 15, 16);
            else
                add(0, 0, 7, 16, 15, 9);
            return;
        }
        const bool isBefore = direction == Direction::WEST || direction == Direction::NORTH;
        const float from = isBefore ? 1.f : 7.f, to = isBefore ? 9.f : 15.f;
        if (isAlongZ) {
            add(from, 0, 0, to, 15, 2);
            add(from, 0, 14, to, 15, 16);
        } else {
            add(0, 0, from, 2, 15, to);
            add(14, 0, from, 16, 15, to);
        }
    }

    Box boxes[3];
    int count;
};

float getOverlap(float from0, float to0, float from1, float to1) {
    return (std::max)(0.0f, (std::min)(to0, to1) - (std::max)(from0, from1));
}

// Exactly a at 0 and b at 1
float mix(float a, float b, float t) {
    return a * (1 - t) + b * t;
}

CellLight mix(const CellLight& a, const CellLight& b, float t) {
    return a * (1 - t) + b * t;
}

} // namespace

void SideLight::getCell(int layer, int i, int j, int* position) const {
    const int* axes = Axes[face];
    position[axes[0]] = cell[axes[0]] + (layer == 0 ? 0 : (face & 1) ? 1 : -1);
    position[axes[1]] = cell[axes[1]] + i - 1;
    position[axes[2]] = cell[axes[2]] + j - 1;
}

SideLight::SideLight() : face(0), cell() {
    for (auto& line : corners)
        for (Point& corner : line)
            corner.shade = 1;
}

void SideLight::calculate(LevelSource* level, Tile* tile, int x, int y, int z, int face, float depth) {
    this->face = face;
    cell[0] = x;
    cell[1] = y;
    cell[2] = z;

    int cells[Layers][3][3];
    for (int layer = depth < 1 ? 0 : 1; layer < Layers; ++layer) {
        for (int i = 0; i < 3; ++i) {
            for (int j = 0; j < 3; ++j) {
                int position[3];
                getCell(layer, i, j, position);
                cells[layer][i][j] = level->getTile(position[0], position[1], position[2]);
            }
        }
    }
    calculateLight(level, tile, cells, depth);
    calculateShade(level, tile, cells, depth);
}

void SideLight::setEven(const CellLight& light) {
    for (auto& line : corners)
        for (Point& corner : line)
            corner = {1, light};
}

// The mean of the cells around a corner, in the two layers by the depth of the side. Only those of one room count: light
// gets to them from the cell in front of the side without leaving the corner.
void SideLight::calculateLight(LevelSource* level, Tile* tile, const int cells[Layers][3][3], float depth) {
    struct Cell {
        bool isOpen = false, isLit = false;
        int parts = 0;
        CellLight light;
    };
    Cell around[Layers][3][3];
    const int firstLayer = depth < 1 ? 0 : 1;
    for (int layer = firstLayer; layer < Layers; ++layer)
        for (int i = 0; i < 3; ++i)
            for (int j = 0; j < 3; ++j) {
                Tile* other = Tile::tiles[cells[layer][i][j]];
                around[layer][i][j].isOpen = !other || !other->isSolidRender() || Tile::lightEmission[other->id] > 0;
                if (!other || !Tile::fillsParts[other->id]) continue;
                int position[3];
                getCell(layer, i, j, position);
                around[layer][i][j].parts = level->getFilledParts(position[0], position[1], position[2]);
            }
    around[firstLayer][1][1].isOpen = true;

    // A bit of the number of a cell for each axis of the side: its layer, then its places along the two others
    static constexpr int Bits[3] = {4, 2, 1};
    static constexpr int UpperSides[3] = {Facing::EAST, Facing::UP, Facing::SOUTH};
    const int upperSides[3] = {face, UpperSides[Axes[face][1]], UpperSides[Axes[face][2]]};

    for (int i = 0; i < 2; ++i) {
        for (int j = 0; j < 2; ++j) {
            const auto getCellAt = [&](int number) -> Cell& {
                return around[number >> 2][i + (number >> 1 & 1)][j + (number & 1)];
            };
            CellLight sums[Layers];
            int counts[Layers] = {};

            int reached[8] = {firstLayer << 2 | (1 - i) << 1 | (1 - j)};
            int reachedCount = 1;
            int reachedBits = 1 << reached[0];
            for (int k = 0; k < reachedCount; ++k) {
                const int number = reached[k], layer = number >> 2;
                Cell& from = getCellAt(number);
                if (!from.isLit) {
                    int position[3];
                    getCell(layer, i + (number >> 1 & 1), j + (number & 1), position);
                    from.light = tile->getLight(level, position[0], position[1], position[2]);
                    from.isLit = true;
                }
                sums[layer] = sums[layer] + from.light;
                ++counts[layer];

                for (int axis = firstLayer; axis < 3; ++axis) {
                    const int next = number ^ Bits[axis];
                    if ((reachedBits >> next & 1) != 0 || !getCellAt(next).isOpen) continue;
                    const int side = next > number ? upperSides[axis] : Facing::OPPOSITE_FACING[upperSides[axis]];
                    if (CellParts::coverSide(from.parts, getCellAt(next).parts, side)) continue;
                    reachedBits |= 1 << next;
                    reached[reachedCount++] = next;
                }
            }

            CellLight& light = corners[i][j].light;
            light = sums[firstLayer] * (1.0f / counts[firstLayer]);
            if (firstLayer == 0 && counts[1] > 0) light = mix(light, sums[1] * (1.0f / counts[1]), depth);
        }
    }
}

// A corner takes shade from the blocks that fill the space around it in front of the side
void SideLight::calculateShade(LevelSource* level, Tile* tile, const int cells[Layers][3][3], float depth) {
    const int* axes = Axes[face];
    const bool isPositive = (face & 1) != 0;

    // The space as halves of cells: the outer ones belong to the cells next to this one
    const int Halves = 4;
    constexpr int cellOfHalf[Halves] = {0, 1, 1, 2};
    float filled[Halves][Halves] = {};
    bool isGlass[Halves][Halves] = {};
    bool isEmpty = true;

    for (int layer = depth < 1 ? 0 : 1; layer < Layers; ++layer) {
        // Across the side, in the cells of the layer
        const float front = layer == 0 ? depth : depth - 1;
        const float from = isPositive ? front : 1 - front - Reach;
        const float share = getOverlap(from, from + Reach, 0, 1) / Reach;
        if (share <= 0) continue;

        for (int i = 0; i < 3; ++i) {
            for (int j = 0; j < 3; ++j) {
                Tile* other = Tile::tiles[cells[layer][i][j]];
                const Caster caster = getCaster(other);
                if (caster == NoCaster || (caster == BoxesCaster && other == tile && isThin(tile))) continue;
                // A side that nothing covers has no block of another kind in its own cell
                if (layer == 0 && i == 1 && j == 1 && caster != BoxesCaster) continue;
                isEmpty = false;

                float part[2][2] = {{1, 1}, {1, 1}};
                if (caster == BoxesCaster) {
                    int position[3];
                    getCell(layer, i, j, position);
                    const Boxes boxes(level, other, position[0], position[1], position[2]);
                    for (int hi = 0; hi < 2; ++hi)
                        for (int hj = 0; hj < 2; ++hj) {
                            float volume = 0;
                            for (const Box& box : boxes)
                                volume += getOverlap(from, from + Reach, box.from[axes[0]], box.to[axes[0]]) *
                                          getOverlap(hi * 0.5f, hi * 0.5f + 0.5f, box.from[axes[1]], box.to[axes[1]]) *
                                          getOverlap(hj * 0.5f, hj * 0.5f + 0.5f, box.from[axes[2]], box.to[axes[2]]);
                            part[hi][hj] = volume / (Reach * 0.5f * 0.5f);
                        }
                }

                for (int hi = 0; hi < Halves; ++hi) {
                    if (cellOfHalf[hi] != i) continue;
                    for (int hj = 0; hj < Halves; ++hj) {
                        if (cellOfHalf[hj] != j) continue;
                        if (caster == GlassCaster)
                            isGlass[hi][hj] = isGlass[hi][hj] || share >= 0.5f;
                        else if (caster == FullCaster)
                            filled[hi][hj] += share;
                        else // Near a thin block there is more shade than it fills of the space
                            filled[hi][hj] += std::sqrt(part[(hi + 1) & 1][(hj + 1) & 1]);
                    }
                }
            }
        }
    }

    for (int i = 0; i < 2; ++i) {
        for (int j = 0; j < 2; ++j) {
            corners[i][j].shade = 1;
            if (isEmpty) continue;

            // In order around the corner
            float around[4];
            int glass = 0;
            float sum = 0;
            for (int k = 0; k < 4; ++k) {
                const int hi = i * 2 + (k == 1 || k == 2), hj = j * 2 + (k >= 2);
                around[k] = (std::min)(filled[hi][hj], 1.0f);
                sum += around[k];
                glass += isGlass[hi][hj];
            }
            // Only an edge of the glass shades, not its middle
            sum += GlassShade * (std::min)(glass, 4 - glass);
            // Two blocks that meet in the corner hide what is behind it
            sum = (std::max)(sum, 3 * (std::min)(around[0], around[2]));
            sum = (std::max)(sum, 3 * (std::min)(around[1], around[3]));
            corners[i][j].shade = 1 - FullShade * (std::min)(sum, 4.0f) / 4;
        }
    }
}

SideLight::Point SideLight::at(float x, float y, float z) const {
    const float position[3] = {x - cell[0], y - cell[1], z - cell[2]};
    const float i = Mth::clamp(position[Axes[face][1]], 0.0f, 1.0f);
    const float j = Mth::clamp(position[Axes[face][2]], 0.0f, 1.0f);

    Point point;
    point.shade =
        mix(mix(corners[0][0].shade, corners[0][1].shade, j), mix(corners[1][0].shade, corners[1][1].shade, j), i);
    point.light =
        mix(mix(corners[0][0].light, corners[0][1].light, j), mix(corners[1][0].light, corners[1][1].light, j), i);
    return point;
}
