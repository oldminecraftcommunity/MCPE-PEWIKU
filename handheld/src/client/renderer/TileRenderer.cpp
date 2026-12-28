#include "TileRenderer.h"

#include <algorithm>
#include <array>
#include <utility>

#include "../Minecraft.h"
#include "HeldLight.h"
#include "SideLight.h"
#include "Tesselator.h"
#include "surface/PlaceHash.h"
#include "surface/TerrainAtlas.h"

#include "../../world/level/LevelSource.h"
#include "../../world/level/tile/Tile.h"
#include "../../world/level/tile/DoorTile.h"
#include "../../world/level/tile/LiquidTile.h"
#include "../../world/level/tile/FenceTile.h"
#include "../../world/level/tile/FenceGateTile.h"
#include "../../world/level/tile/FireTile.h"
#include "../../world/level/tile/ThinFenceTile.h"
#include "../../world/level/tile/BedTile.h"
#include "../../world/level/tile/StemTile.h"
#include "../../world/level/tile/StairTile.h"
#include "../../world/Direction.h"
#include "../../world/Facing.h"
#include "tileentity/TileEntityRenderer.h"
#include "EntityTileRenderer.h"

static float getDepth(const Tile* tt, int face) {
    switch (face) {
    case Facing::DOWN: return 1 - tt->yy0;
    case Facing::UP: return tt->yy1;
    case Facing::NORTH: return 1 - tt->zz0;
    case Facing::SOUTH: return tt->zz1;
    case Facing::WEST: return 1 - tt->xx0;
    default: return tt->xx1;
    }
}

void TileRenderer::lightTile(Tile* tt, int x, int y, int z) {
    const int whole = tt->getColor(level, x, y, z);
    float color[4] = {0, 0, 0, 1};
    for (int i = 0; i < 3; ++i)
        color[i] = (whole >> (16 - 8 * i) & 0xff) / 255.0f;
    // The colour of these plants changes with that of the grass
    if (tt == Tile::tallgrass || tt == Tile::reeds) sidePainter.paintGrass(x, y, z, color);
    Tesselator::instance.color(color[0], color[1], color[2]);
    Tesselator::instance.light(tt->getLight(level, x, y, z));
}

void TileRenderer::lightSide(Tile* tt, int x, int y, int z, int face, float depth, int color) {
    // Lava glows evenly
    const bool isSmooth = Minecraft::useAmbientOcclusion && tt->material != Material::lava;
    sidePainter.setSide(tt, x, y, z, face, depth, isSmooth);
    sidePainter.setSurface(tt, face, color);
    sideTile = tt;
    sideX = x;
    sideY = y;
    sideZ = z;
    sideFace = face;
    isSideLit = true;
}

void TileRenderer::tesselateSide(const Corner* q) {
    if (!isSideLit) {
        for (int k = 0; k < 4; ++k)
            Tesselator::instance.vertexUV(q[k].x, q[k].y, q[k].z, q[k].u, q[k].v);
        return;
    }
    if (cover) {
        tesselateCover(q);
        return;
    }
    if (!isSideInParts) {
        putSide(q);
        return;
    }
    const SidePicture picture(q);
    for (const SidePattern::Part& part : sidePattern->getParts(sideTile, sideX, sideY, sideZ, sideFace, picture)) {
        Corner corners[4];
        if (picture.cut(part.pixels, corners)) putSide(corners, part.tone);
    }
}

void TileRenderer::putSide(const Corner* q, const std::array<float, 3>& tone) {
    SideVertex corners[4];
    for (int k = 0; k < 4; ++k) {
        corners[k] = sidePainter.getCorner(q[k].x, q[k].y, q[k].z, q[k].u, q[k].v);
        for (int i = 0; i < 3; ++i)
            corners[k].color[i] *= tone[i];
    }
    std::array<SideVertex, 8> halves;
    for (const SideVertex& vertex : SideVertex::split(corners, halves))
        vertex.put();
}

void TileRenderer::tesselateGlassPane(ThinFenceTile& tt, int x, int y, int z, bool n, bool s, bool w, bool e) {
    constexpr int Size = TerrainAtlas::TileSize, Middle = Size / 2;
    // The edges lie on the block above and below
    constexpr float Gap = 0.001f, LastPixel = Size - 0.01f;
    const int texture = tt.getTexture(0, 0);
    const auto toPlace = [](int tile, float pixel) { return (tile * Size + pixel) / (TerrainAtlas::Columns * Size); };
    const float u0 = toPlace(texture % TerrainAtlas::Columns, 0),
                u1 = toPlace(texture % TerrainAtlas::Columns, LastPixel);
    const float v0 = toPlace(texture / TerrainAtlas::Columns, 0),
                v1 = toPlace(texture / TerrainAtlas::Columns, LastPixel);

    const bool isAlone = !n && !s && !w && !e;
    for (const bool isAlongX : {true, false}) {
        const int from = isAlone || (isAlongX ? w : n) ? 0 : Middle, to = isAlone || (isAlongX ? e : s) ? Size : Middle;
        if (from == to) continue;
        for (const bool isBack : {false, true}) {
            const float first = isBack ? 1.0f : 0.0f, last = 1 - first;
            const auto getCorner = [&](float along, float up, float u, float v) {
                return Corner{x + (isAlongX ? along : 0.5f), y + up, z + (isAlongX ? 0.5f : along), u, v};
            };
            const Corner whole[4] = {
                getCorner(first, 1 - Gap, u0, v0), getCorner(first, Gap, u0, v1), getCorner(last, Gap, u1, v1),
                getCorner(last, 1 - Gap, u1, v0)
            };
            const SidePicture picture(whole);
            const int left = isBack ? Size - to : from, right = isBack ? Size - from : to;
            for (const SidePattern::Part& part : sidePattern->getPane(tt, x, y, z, picture, left, right)) {
                Corner corners[4];
                if (!picture.cut(part.pixels, corners)) continue;
                for (const Corner& corner : corners)
                    Tesselator::instance.vertexUV(corner.x, corner.y, corner.z, corner.u, corner.v);
            }
        }
    }
}

void TileRenderer::addCovers(Tile* tt, int x, int y, int z, int face) {
    for (const GroundBlend::Cover& each : groundBlend->getCovers(tt, x, y, z, face)) {
        // A fringe belongs to the upper side of its tile, and its picture never turns
        sidePainter.setSurface(each.tile, each.isFringe ? Facing::UP : face, each.tile->getColor(level, x, y, z));
        cover = &each;
        renderFace(each.isFringe ? Tile::grass : each.tile, (float)x, (float)y, (float)z, face, each.texture);
        cover = nullptr;
    }
}

void TileRenderer::tesselateCover(const Corner* q) {
    // The pictures of fringes have nothing below this part of the side
    constexpr float FringeHeight = 5 / 16.0f;

    const auto mix = [](const Corner& a, const Corner& b, float share) {
        return Corner{
            Mth::lerp(a.x, b.x, share), Mth::lerp(a.y, b.y, share), Mth::lerp(a.z, b.z, share),
            Mth::lerp(a.u, b.u, share), Mth::lerp(a.v, b.v, share)
        };
    };

    // The corners by their places along the two axes of the side
    const int* axes = SideLight::Axes[sideFace];
    const Corner middle = mix(q[0], q[2], 0.5f);
    const float middles[3] = {middle.x, middle.y, middle.z};
    Corner corners[2][2];
    int places[4][2];
    for (int k = 0; k < 4; ++k) {
        const float position[3] = {q[k].x, q[k].y, q[k].z};
        for (int axis = 0; axis < 2; ++axis)
            places[k][axis] = position[axes[axis + 1]] > middles[axes[axis + 1]];
        corners[places[k][0]][places[k][1]] = q[k];
    }
    if (cover->isFringe)
        for (auto& line : corners)
            line[0] = mix(line[1], line[0], FringeHeight);

    GroundBlend::cut(cover->shares, pieces);
    for (const GroundBlend::Piece& piece : pieces) {
        SideVertex vertices[4];
        for (int k = 0; k < 4; ++k) {
            const int i = places[k][0] ? piece.i1 : piece.i0, j = places[k][1] ? piece.j1 : piece.j0;
            const float alongI = i / (float)GroundBlend::Parts, alongJ = j / (float)GroundBlend::Parts;
            const Corner corner =
                mix(mix(corners[0][0], corners[1][0], alongI), mix(corners[0][1], corners[1][1], alongI), alongJ);
            vertices[k] = sidePainter.getCorner(corner.x, corner.y, corner.z, corner.u, corner.v, cover->shares[i][j]);
        }
        std::array<SideVertex, 8> halves;
        const auto quads = SideVertex::split(vertices, halves);
        covers.insert(covers.end(), quads.begin(), quads.end());
    }
}

TileRenderer::TileRenderer(LevelSource* level /* = nullptr */)
    : level(level),
      fixedTexture(-1),
      xFlipTexture(false),
      noCulling(false),
      isSideLit(false),
      sideTile(nullptr),
      sideX(0),
      sideY(0),
      sideZ(0),
      sideFace(0),
      sidePainter(level, nullptr),
      isSideInParts(false),
      cover(nullptr) {}

TileRenderer::TileRenderer(LevelSource* level, ColdMap* coldMap, bool isGroundBlending)
    : level(level),
      fixedTexture(-1),
      xFlipTexture(false),
      noCulling(false),
      isSideLit(false),
      sideTile(nullptr),
      sideX(0),
      sideY(0),
      sideZ(0),
      sideFace(0),
      sidePainter(level, coldMap),
      sidePattern(std::in_place, level),
      isSideInParts(false),
      groundBlend(std::in_place, level, isGroundBlending),
      cover(nullptr) {}

bool TileRenderer::tesselateBlockInWorld(Tile* tt, int x, int y, int z) {
    const int color = tt->getColor(level, x, y, z);
    bool changed = false;
    for (int face = 0; face < 6; ++face) {
        const int nextX = x + Facing::STEP_X[face], nextY = y + Facing::STEP_Y[face], nextZ = z + Facing::STEP_Z[face];
        if (!noCulling && !tt->shouldRenderFace(level, nextX, nextY, nextZ, face)) continue;

        // Only the top of the grass takes its colour
        const bool isPlain = tt == Tile::grass && face != Facing::UP;
        lightSide(tt, x, y, z, face, getDepth(tt, face), isPlain ? 0xffffff : color);
        int texture = tt->getTexture(level, x, y, z, face);
        // The green over the side is a cover
        if (groundBlend && isPlain && texture == TerrainAtlas::GrassSide) texture = TerrainAtlas::BareGrassSide;
        // Only a few blocks of ice are scratched
        if (groundBlend && tt == Tile::ice && getPlaceHash(x, y, z) > 0.2f) texture = TerrainAtlas::PlainIce;
        isSideInParts = sidePattern && SidePattern::isInParts(tt, texture);
        renderFace(tt, (float)x, (float)y, (float)z, face, texture);
        isSideInParts = false;
        if (groundBlend) addCovers(tt, x, y, z, face);
        changed = true;
    }
    isSideLit = false;
    return changed;
}

void TileRenderer::renderFace(Tile* tt, float x, float y, float z, int face, int tex) {
    using RenderFace = void (TileRenderer::*)(Tile*, float, float, float, int);
    static const RenderFace renderFaces[6] = {
        &TileRenderer::renderFaceDown, &TileRenderer::renderFaceUp, &TileRenderer::renderNorth,
        &TileRenderer::renderSouth,    &TileRenderer::renderWest,   &TileRenderer::renderEast,
    };
    (this->*renderFaces[face])(tt, x, y, z, tex);
}

void TileRenderer::tesselateInWorld(Tile* tile, int x, int y, int z, int fixedTexture) {
    this->fixedTexture = fixedTexture;
    tesselateInWorld(tile, x, y, z);
    this->fixedTexture = -1;
}

bool TileRenderer::tesselateInWorld(Tile* tt, int x, int y, int z) {
    int shape = tt->getRenderShape();
    tt->updateShape(level, x, y, z);

    if (shape == Tile::SHAPE_BLOCK) {
        return tesselateBlockInWorld(tt, x, y, z);
    } else if (shape == Tile::SHAPE_WATER) {
        return tesselateWaterInWorld(tt, x, y, z);
    } else if (shape == Tile::SHAPE_CACTUS) {
        return tesselateCactusInWorld(tt, x, y, z);
    } else if (shape == Tile::SHAPE_CROSS_TEXTURE) {
        return tesselateCrossInWorld(tt, x, y, z);
    } else if (shape == Tile::SHAPE_STEM) {
        return tesselateStemInWorld(tt, x, y, z);
    } else if (shape == Tile::SHAPE_ROWS) {
        return tesselateRowInWorld(tt, x, y, z);
    } else if (shape == Tile::SHAPE_TORCH) {
        return tesselateTorchInWorld(tt, x, y, z);
    } else if (shape == Tile::SHAPE_FIRE) {
        return tesselateFireInWorld(tt, x, y, z);
        //} else if (shape == Tile::SHAPE_RED_DUST) {
        //    return tesselateDustInWorld(tt, x, y, z);
    } else if (shape == Tile::SHAPE_LADDER) {
        return tesselateLadderInWorld(tt, x, y, z);
    } else if (shape == Tile::SHAPE_DOOR) {
        return tesselateDoorInWorld(tt, x, y, z);
        //} else if (shape == Tile::SHAPE_RAIL) {
        //    return tesselateRailInWorld(tt, x, y, z);
    } else if (shape == Tile::SHAPE_STAIRS) {
        return tesselateStairsInWorld((StairTile*)tt, x, y, z);
    } else if (shape == Tile::SHAPE_FENCE) {
        return tesselateFenceInWorld((FenceTile*)tt, x, y, z);
    } else if (shape == Tile::SHAPE_FENCE_GATE) {
        return tesselateFenceGateInWorld((FenceGateTile*)tt, x, y, z);
        //} else if (shape == Tile::SHAPE_LEVER) {
        //    return tesselateLeverInWorld(tt, x, y, z);
        //} else if (shape == Tile::SHAPE_BED) {
        //    return tesselateBedInWorld(tt, x, y, z);
        //} else if (shape == Tile::SHAPE_DIODE) {
        //    return tesselateDiodeInWorld(tt, x, y, z);
    } else if (shape == Tile::SHAPE_IRON_FENCE) {
        return tesselateThinFenceInWorld((ThinFenceTile*)tt, x, y, z);
    } else if (shape == Tile::SHAPE_BED) {
        return tesselateBedInWorld(tt, x, y, z);
    } else {
        return false;
    }
}

void TileRenderer::tesselateInWorldNoCulling(Tile* tile, int x, int y, int z) {
    noCulling = true;
    tesselateInWorld(tile, x, y, z);
    noCulling = false;
}

bool TileRenderer::tesselateFireInWorld(Tile* tt, int x, int y, int z) {
    struct Uv {
        float u0, u1, v0, v1;
    };
    const auto uvOf = [](int tex) {
        const int xt = (tex & 0xf) << 4;
        const int yt = tex & 0xf0;
        return Uv{xt / 256.0f, (xt + 15.99f) / 256.0f, yt / 256.0f, (yt + 15.99f) / 256.0f};
    };

    Tesselator& t = Tesselator::instance;

    lightTile(tt, x, y, z);

    // Two textures for the two layers of flames, the same one for FireTile
    const int texA = fixedTexture >= 0 ? fixedTexture : tt->getTexture(0);
    const int texB = fixedTexture >= 0 ? fixedTexture : tt->getTexture(1);
    const Uv a = uvOf(texA);
    const Uv b = texB == texA ? a : uvOf(texB);

    float h = 1.4f;
    if (level->isSolidBlockingTile(x, y - 1, z) || Tile::fire->canBurn(level, x, y - 1, z)) {
        // Standing on the ground: two crossed pairs of slanted sheets
        float x0 = x + 0.5f + 0.2f;
        float x1 = x + 0.5f - 0.2f;
        float z0 = z + 0.5f + 0.2f;
        float z1 = z + 0.5f - 0.2f;
        float x0_ = x + 0.5f - 0.3f;
        float x1_ = x + 0.5f + 0.3f;
        float z0_ = z + 0.5f - 0.3f;
        float z1_ = z + 0.5f + 0.3f;

        t.vertexUV(x0_, y + h, z + 1.0f, a.u1, a.v0);
        t.vertexUV(x0, y + 0.0f, z + 1.0f, a.u1, a.v1);
        t.vertexUV(x0, y + 0.0f, z + 0.0f, a.u0, a.v1);
        t.vertexUV(x0_, y + h, z + 0.0f, a.u0, a.v0);

        t.vertexUV(x1_, y + h, z + 0.0f, a.u1, a.v0);
        t.vertexUV(x1, y + 0.0f, z + 0.0f, a.u1, a.v1);
        t.vertexUV(x1, y + 0.0f, z + 1.0f, a.u0, a.v1);
        t.vertexUV(x1_, y + h, z + 1.0f, a.u0, a.v0);

        t.vertexUV(x + 1.0f, y + h, z1_, b.u1, b.v0);
        t.vertexUV(x + 1.0f, y + 0.0f, z1, b.u1, b.v1);
        t.vertexUV(x + 0.0f, y + 0.0f, z1, b.u0, b.v1);
        t.vertexUV(x + 0.0f, y + h, z1_, b.u0, b.v0);

        t.vertexUV(x + 0.0f, y + h, z0_, b.u1, b.v0);
        t.vertexUV(x + 0.0f, y + 0.0f, z0, b.u1, b.v1);
        t.vertexUV(x + 1.0f, y + 0.0f, z0, b.u0, b.v1);
        t.vertexUV(x + 1.0f, y + h, z0_, b.u0, b.v0);

        x0 = x + 0.5f - 0.5f;
        x1 = x + 0.5f + 0.5f;
        z0 = z + 0.5f - 0.5f;
        z1 = z + 0.5f + 0.5f;
        x0_ = x + 0.5f - 0.4f;
        x1_ = x + 0.5f + 0.4f;
        z0_ = z + 0.5f - 0.4f;
        z1_ = z + 0.5f + 0.4f;

        t.vertexUV(x0_, y + h, z + 0.0f, b.u0, b.v0);
        t.vertexUV(x0, y + 0.0f, z + 0.0f, b.u0, b.v1);
        t.vertexUV(x0, y + 0.0f, z + 1.0f, b.u1, b.v1);
        t.vertexUV(x0_, y + h, z + 1.0f, b.u1, b.v0);

        t.vertexUV(x1_, y + h, z + 1.0f, b.u0, b.v0);
        t.vertexUV(x1, y + 0.0f, z + 1.0f, b.u0, b.v1);
        t.vertexUV(x1, y + 0.0f, z + 0.0f, b.u1, b.v1);
        t.vertexUV(x1_, y + h, z + 0.0f, b.u1, b.v0);

        t.vertexUV(x + 0.0f, y + h, z1_, a.u0, a.v0);
        t.vertexUV(x + 0.0f, y + 0.0f, z1, a.u0, a.v1);
        t.vertexUV(x + 1.0f, y + 0.0f, z1, a.u1, a.v1);
        t.vertexUV(x + 1.0f, y + h, z1_, a.u1, a.v0);

        t.vertexUV(x + 1.0f, y + h, z0_, a.u0, a.v0);
        t.vertexUV(x + 1.0f, y + 0.0f, z0, a.u0, a.v1);
        t.vertexUV(x + 0.0f, y + 0.0f, z0, a.u1, a.v1);
        t.vertexUV(x + 0.0f, y + h, z0_, a.u1, a.v0);
        return true;
    }

    // Next to burning tiles: a sheet leaning on each of them, seen from both sides
    const float r = 0.2f;
    const float yo = 1 / 16.0f;
    Uv s = ((x + y + z) & 1) ? b : a;
    if (((x / 2 + y / 2 + z / 2) & 1) == 0) std::swap(s.u0, s.u1);

    if (Tile::fire->canBurn(level, x - 1, y, z)) {
        t.vertexUV(x + r, y + h + yo, z + 1.0f, s.u0, s.v0);
        t.vertexUV(x + 0.0f, y + 0.0f + yo, z + 1.0f, s.u0, s.v1);
        t.vertexUV(x + 0.0f, y + 0.0f + yo, z + 0.0f, s.u1, s.v1);
        t.vertexUV(x + r, y + h + yo, z + 0.0f, s.u1, s.v0);

        t.vertexUV(x + r, y + h + yo, z + 0.0f, s.u1, s.v0);
        t.vertexUV(x + 0.0f, y + 0.0f + yo, z + 0.0f, s.u1, s.v1);
        t.vertexUV(x + 0.0f, y + 0.0f + yo, z + 1.0f, s.u0, s.v1);
        t.vertexUV(x + r, y + h + yo, z + 1.0f, s.u0, s.v0);
    }
    if (Tile::fire->canBurn(level, x + 1, y, z)) {
        t.vertexUV(x + 1 - r, y + h + yo, z + 0.0f, s.u1, s.v0);
        t.vertexUV(x + 1.0f, y + 0.0f + yo, z + 0.0f, s.u1, s.v1);
        t.vertexUV(x + 1.0f, y + 0.0f + yo, z + 1.0f, s.u0, s.v1);
        t.vertexUV(x + 1 - r, y + h + yo, z + 1.0f, s.u0, s.v0);

        t.vertexUV(x + 1 - r, y + h + yo, z + 1.0f, s.u0, s.v0);
        t.vertexUV(x + 1.0f, y + 0.0f + yo, z + 1.0f, s.u0, s.v1);
        t.vertexUV(x + 1.0f, y + 0.0f + yo, z + 0.0f, s.u1, s.v1);
        t.vertexUV(x + 1 - r, y + h + yo, z + 0.0f, s.u1, s.v0);
    }
    if (Tile::fire->canBurn(level, x, y, z - 1)) {
        t.vertexUV(x + 0.0f, y + h + yo, z + r, s.u0, s.v0);
        t.vertexUV(x + 0.0f, y + 0.0f + yo, z + 0.0f, s.u0, s.v1);
        t.vertexUV(x + 1.0f, y + 0.0f + yo, z + 0.0f, s.u1, s.v1);
        t.vertexUV(x + 1.0f, y + h + yo, z + r, s.u1, s.v0);

        t.vertexUV(x + 1.0f, y + h + yo, z + r, s.u1, s.v0);
        t.vertexUV(x + 1.0f, y + 0.0f + yo, z + 0.0f, s.u1, s.v1);
        t.vertexUV(x + 0.0f, y + 0.0f + yo, z + 0.0f, s.u0, s.v1);
        t.vertexUV(x + 0.0f, y + h + yo, z + r, s.u0, s.v0);
    }
    if (Tile::fire->canBurn(level, x, y, z + 1)) {
        t.vertexUV(x + 1.0f, y + h + yo, z + 1 - r, s.u1, s.v0);
        t.vertexUV(x + 1.0f, y + 0.0f + yo, z + 1.0f, s.u1, s.v1);
        t.vertexUV(x + 0.0f, y + 0.0f + yo, z + 1.0f, s.u0, s.v1);
        t.vertexUV(x + 0.0f, y + h + yo, z + 1 - r, s.u0, s.v0);

        t.vertexUV(x + 0.0f, y + h + yo, z + 1 - r, s.u0, s.v0);
        t.vertexUV(x + 0.0f, y + 0.0f + yo, z + 1.0f, s.u0, s.v1);
        t.vertexUV(x + 1.0f, y + 0.0f + yo, z + 1.0f, s.u1, s.v1);
        t.vertexUV(x + 1.0f, y + h + yo, z + 1 - r, s.u1, s.v0);
    }
    if (Tile::fire->canBurn(level, x, y + 1, z)) {
        // Under a burning ceiling: two sheets slanting down from it
        y++;
        h = -0.2f;
        if (((x + y + z) & 1) == 0) {
            t.vertexUV(x + 0.0f, y + h, z + 0.0f, a.u1, a.v0);
            t.vertexUV(x + 1.0f, y + 0.0f, z + 0.0f, a.u1, a.v1);
            t.vertexUV(x + 1.0f, y + 0.0f, z + 1.0f, a.u0, a.v1);
            t.vertexUV(x + 0.0f, y + h, z + 1.0f, a.u0, a.v0);

            t.vertexUV(x + 1.0f, y + h, z + 1.0f, b.u1, b.v0);
            t.vertexUV(x + 0.0f, y + 0.0f, z + 1.0f, b.u1, b.v1);
            t.vertexUV(x + 0.0f, y + 0.0f, z + 0.0f, b.u0, b.v1);
            t.vertexUV(x + 1.0f, y + h, z + 0.0f, b.u0, b.v0);
        } else {
            t.vertexUV(x + 0.0f, y + h, z + 1.0f, a.u1, a.v0);
            t.vertexUV(x + 0.0f, y + 0.0f, z + 0.0f, a.u1, a.v1);
            t.vertexUV(x + 1.0f, y + 0.0f, z + 0.0f, a.u0, a.v1);
            t.vertexUV(x + 1.0f, y + h, z + 1.0f, a.u0, a.v0);

            t.vertexUV(x + 1.0f, y + h, z + 0.0f, b.u1, b.v0);
            t.vertexUV(x + 1.0f, y + 0.0f, z + 1.0f, b.u1, b.v1);
            t.vertexUV(x + 0.0f, y + 0.0f, z + 1.0f, b.u0, b.v1);
            t.vertexUV(x + 0.0f, y + h, z + 0.0f, b.u0, b.v0);
        }
    }
    return true;
}

bool TileRenderer::tesselateTorchInWorld(Tile* tt, int x, int y, int z) {
    int dir = level->getData(x, y, z);

    lightTile(tt, x, y, z);

    float r = 0.40f;
    float r2 = 0.5f - r;
    float h = 0.20f;
    if (dir == 1) {
        tesselateTorch(tt, (float)x - r2, (float)y + h, (float)z, -r, 0);
    } else if (dir == 2) {
        tesselateTorch(tt, (float)x + r2, (float)y + h, (float)z, +r, 0);
    } else if (dir == 3) {
        tesselateTorch(tt, (float)x, (float)y + h, (float)z - r2, 0, -r);
    } else if (dir == 4) {
        tesselateTorch(tt, (float)x, (float)y + h, (float)z + r2, 0, +r);
    } else {
        tesselateTorch(tt, (float)x, (float)y, (float)z, 0, 0);
    }
    return true;
}

bool TileRenderer::tesselateLadderInWorld(Tile* tt, int x, int y, int z) {
    Tesselator& t = Tesselator::instance;

    int tex = tt->getTexture(0);

    if (fixedTexture >= 0) tex = fixedTexture;

    lightTile(tt, x, y, z);
    int xt = ((tex & 0xf) << 4);
    int yt = tex & 0xf0;

    float u0 = (xt) / 256.0f;
    float u1 = (xt + 15.99f) / 256.0f;
    float v0 = (yt) / 256.0f;
    float v1 = (yt + 15.99f) / 256.0f;

    int face = level->getData(x, y, z);

    float o = 0 / 16.0f;
    float r = 0.05f;
    if (face == 5) {
        t.vertexUV(x + r, y + 1 + o, z + 1 + o, u0, v0);
        t.vertexUV(x + r, y + 0 - o, z + 1 + o, u0, v1);
        t.vertexUV(x + r, y + 0 - o, z + 0 - o, u1, v1);
        t.vertexUV(x + r, y + 1 + o, z + 0 - o, u1, v0);
    }
    if (face == 4) {
        t.vertexUV(x + 1 - r, y + 0 - o, z + 1 + o, u1, v1);
        t.vertexUV(x + 1 - r, y + 1 + o, z + 1 + o, u1, v0);
        t.vertexUV(x + 1 - r, y + 1 + o, z + 0 - o, u0, v0);
        t.vertexUV(x + 1 - r, y + 0 - o, z + 0 - o, u0, v1);
    }
    if (face == 3) {
        t.vertexUV(x + 1 + o, y + 0 - o, z + r, u1, v1);
        t.vertexUV(x + 1 + o, y + 1 + o, z + r, u1, v0);
        t.vertexUV(x + 0 - o, y + 1 + o, z + r, u0, v0);
        t.vertexUV(x + 0 - o, y + 0 - o, z + r, u0, v1);
    }
    if (face == 2) {
        t.vertexUV(x + 1 + o, y + 1 + o, z + 1 - r, u0, v0);
        t.vertexUV(x + 1 + o, y + 0 - o, z + 1 - r, u0, v1);
        t.vertexUV(x + 0 - o, y + 0 - o, z + 1 - r, u1, v1);
        t.vertexUV(x + 0 - o, y + 1 + o, z + 1 - r, u1, v0);
    }

    return true;
}

bool TileRenderer::tesselateCrossInWorld(Tile* tt, int x, int y, int z) {
    lightTile(tt, x, y, z);

    float xt = float(x);
    float yt = float(y);
    float zt = float(z);

    if (tt == Tile::tallgrass) {
        long seed = (x * 3129871) ^ (z * 116129781l) ^ (y);
        seed = seed * seed * 42317861 + seed * 11;

        xt += ((((seed >> 16) & 0xf) / 15.0f) - 0.5f) * 0.5f;
        yt += ((((seed >> 20) & 0xf) / 15.0f) - 1.0f) * 0.2f;
        zt += ((((seed >> 24) & 0xf) / 15.0f) - 0.5f) * 0.5f;
    }

    tesselateCrossTexture(tt, level->getData(x, y, z), xt, yt, zt);
    return true;
}

bool TileRenderer::tesselateStemInWorld(Tile* _tt, int x, int y, int z) {
    StemTile* tt = (StemTile*)_tt;
    lightTile(tt, x, y, z);

    tt->updateShape(level, x, y, z);
    int dir = tt->getConnectDir(level, x, y, z);
    if (dir < 0) {
        tesselateStemTexture(tt, level->getData(x, y, z), tt->yy1, float(x), float(y - 1 / 16.0f), float(z));
    } else {
        tesselateStemTexture(tt, level->getData(x, y, z), 0.5f, float(x), float(y - 1 / 16.0f), float(z));
        tesselateStemDirTexture(tt, level->getData(x, y, z), dir, tt->yy1, float(x), float(y - 1 / 16.0f), float(z));
    }
    return true;
}
void TileRenderer::tesselateTorch(Tile* tt, float x, float y, float z, float xxa, float zza) {
    Tesselator& t = Tesselator::instance;
    int tex = tt->getTexture(0);

    if (fixedTexture >= 0) tex = fixedTexture;
    int xt = (tex & 0xf) << 4;
    int yt = tex & 0xf0;
    float u0 = (xt) / 256.0f;
    float u1 = (xt + 15.99f) / 256.0f;
    float v0 = (yt) / 256.0f;
    float v1 = (yt + 15.99f) / 256.0f;

    float uc0 = u0 + 7 / 256.0f;
    float vc0 = v0 + 6 / 256.0f;
    float uc1 = u0 + 9 / 256.0f;
    float vc1 = v0 + 8 / 256.0f;
    x += 0.5f;
    z += 0.5f;

    float x0 = x - 0.5f;
    float x1 = x + 0.5f;
    float z0 = z - 0.5f;
    float z1 = z + 0.5f;
    float r = 1 / 16.0f;

    float h = 10.0f / 16.0f;
    t.vertexUV(x + xxa * (1 - h) - r, y + h, z + zza * (1 - h) - r, uc0, vc0);
    t.vertexUV(x + xxa * (1 - h) - r, y + h, z + zza * (1 - h) + r, uc0, vc1);
    t.vertexUV(x + xxa * (1 - h) + r, y + h, z + zza * (1 - h) + r, uc1, vc1);
    t.vertexUV(x + xxa * (1 - h) + r, y + h, z + zza * (1 - h) - r, uc1, vc0);

    t.vertexUV(x - r, y + 1, z0, u0, v0);
    t.vertexUV(x - r + xxa, y + 0, z0 + zza, u0, v1);
    t.vertexUV(x - r + xxa, y + 0, z1 + zza, u1, v1);
    t.vertexUV(x - r, y + 1, z1, u1, v0);

    t.vertexUV(x + r, y + 1, z1, u0, v0);
    t.vertexUV(x + xxa + r, y + 0, z1 + zza, u0, v1);
    t.vertexUV(x + xxa + r, y + 0, z0 + zza, u1, v1);
    t.vertexUV(x + r, y + 1, z0, u1, v0);

    t.vertexUV(x0, y + 1, z + r, u0, v0);
    t.vertexUV(x0 + xxa, y + 0, z + r + zza, u0, v1);
    t.vertexUV(x1 + xxa, y + 0, z + r + zza, u1, v1);
    t.vertexUV(x1, y + 1, z + r, u1, v0);

    t.vertexUV(x1, y + 1, z - r, u0, v0);
    t.vertexUV(x1 + xxa, y + 0, z - r + zza, u0, v1);
    t.vertexUV(x0 + xxa, y + 0, z - r + zza, u1, v1);
    t.vertexUV(x0, y + 1, z - r, u1, v0);
}

void TileRenderer::tesselateCrossTexture(Tile* tt, int data, float x, float y, float z) {
    Tesselator& t = Tesselator::instance;

    int tex = tt->getTexture(0, data);

    if (fixedTexture >= 0) tex = fixedTexture;
    int xt = (tex & 0xf) << 4;
    int yt = tex & 0xf0;
    float u0 = (xt) / 256.0f;
    float u1 = (xt + 15.99f) / 256.0f;
    float v0 = (yt) / 256.0f;
    float v1 = (yt + 15.99f) / 256.0f;

    float x0 = x + 0.5f - 0.45f;
    float x1 = x + 0.5f + 0.45f;
    float z0 = z + 0.5f - 0.45f;
    float z1 = z + 0.5f + 0.45f;

    t.vertexUV(x0, y + 1, z0, u0, v0);
    t.vertexUV(x0, y + 0, z0, u0, v1);
    t.vertexUV(x1, y + 0, z1, u1, v1);
    t.vertexUV(x1, y + 1, z1, u1, v0);

    t.vertexUV(x1, y + 1, z1, u0, v0);
    t.vertexUV(x1, y + 0, z1, u0, v1);
    t.vertexUV(x0, y + 0, z0, u1, v1);
    t.vertexUV(x0, y + 1, z0, u1, v0);

    t.vertexUV(x0, y + 1, z1, u0, v0);
    t.vertexUV(x0, y + 0, z1, u0, v1);
    t.vertexUV(x1, y + 0, z0, u1, v1);
    t.vertexUV(x1, y + 1, z0, u1, v0);

    t.vertexUV(x1, y + 1, z0, u0, v0);
    t.vertexUV(x1, y + 0, z0, u0, v1);
    t.vertexUV(x0, y + 0, z1, u1, v1);
    t.vertexUV(x0, y + 1, z1, u1, v0);
}
void TileRenderer::tesselateStemTexture(Tile* tt, int data, float h, float x, float y, float z) {
    Tesselator& t = Tesselator::instance;
    int tex = tt->getTexture(0, data);
    if (fixedTexture >= 0) tex = fixedTexture;
    int xt = (tex & 0xf) << 4;
    int yt = tex & 0xf0;
    float u0 = (xt) / 256.0f;
    float u1 = (xt + 15.99f) / 256.0f;
    float v0 = (yt) / 256.0f;
    float v1 = (yt + 15.99f * h) / 256.0f;

    float x0 = x + 0.5f - 0.45f;
    float x1 = x + 0.5f + 0.45f;
    float z0 = z + 0.5f - 0.45f;
    float z1 = z + 0.5f + 0.45f;

    t.vertexUV(x0, y + h, z0, u0, v0);
    t.vertexUV(x0, y + 0, z0, u0, v1);
    t.vertexUV(x1, y + 0, z1, u1, v1);
    t.vertexUV(x1, y + h, z1, u1, v0);

    t.vertexUV(x1, y + h, z1, u0, v0);
    t.vertexUV(x1, y + 0, z1, u0, v1);
    t.vertexUV(x0, y + 0, z0, u1, v1);
    t.vertexUV(x0, y + h, z0, u1, v0);

    t.vertexUV(x0, y + h, z1, u0, v0);
    t.vertexUV(x0, y + 0, z1, u0, v1);
    t.vertexUV(x1, y + 0, z0, u1, v1);
    t.vertexUV(x1, y + h, z0, u1, v0);

    t.vertexUV(x1, y + h, z0, u0, v0);
    t.vertexUV(x1, y + 0, z0, u0, v1);
    t.vertexUV(x0, y + 0, z1, u1, v1);
    t.vertexUV(x0, y + h, z1, u1, v0);
}
void TileRenderer::tesselateStemDirTexture(Tile* tt, int data, int dir, float h, float x, float y, float z) {
    Tesselator& t = Tesselator::instance;

    int tex = tt->getTexture(0, data) + 16;

    if (fixedTexture >= 0) tex = fixedTexture;
    int xt = (tex & 0xf) << 4;
    int yt = tex & 0xf0;
    float u0 = (xt) / 256.0f;
    float u1 = (xt + 15.99f) / 256.0f;
    float v0 = (yt) / 256.0f;
    float v1 = (yt + 15.99f * h) / 256.0f;

    float x0 = x + 0.5f - 0.5f;
    float x1 = x + 0.5f + 0.5f;
    float z0 = z + 0.5f - 0.5f;
    float z1 = z + 0.5f + 0.5f;

    float xm = x + 0.5f;
    float zm = z + 0.5f;

    if ((dir + 1) / 2 % 2 == 1) {
        float tmp = u1;
        u1 = u0;
        u0 = tmp;
    }

    if (dir < 2) {
        t.vertexUV(x0, y + h, zm, u0, v0);
        t.vertexUV(x0, y + 0, zm, u0, v1);
        t.vertexUV(x1, y + 0, zm, u1, v1);
        t.vertexUV(x1, y + h, zm, u1, v0);

        t.vertexUV(x1, y + h, zm, u1, v0);
        t.vertexUV(x1, y + 0, zm, u1, v1);
        t.vertexUV(x0, y + 0, zm, u0, v1);
        t.vertexUV(x0, y + h, zm, u0, v0);
    } else {

        t.vertexUV(xm, y + h, z1, u0, v0);
        t.vertexUV(xm, y + 0, z1, u0, v1);
        t.vertexUV(xm, y + 0, z0, u1, v1);
        t.vertexUV(xm, y + h, z0, u1, v0);

        t.vertexUV(xm, y + h, z0, u1, v0);
        t.vertexUV(xm, y + 0, z0, u1, v1);
        t.vertexUV(xm, y + 0, z1, u0, v1);
        t.vertexUV(xm, y + h, z1, u0, v0);
    }
}

bool TileRenderer::isLiquidSideSeen(int x, int y, int z, int face) {
    const int dx = Facing::STEP_X[face], dy = Facing::STEP_Y[face], dz = Facing::STEP_Z[face];
    if (level->getTile(x + dx, y + dy, z + dz) != Tile::glass->id) return true;
    const int bx = x + 2 * dx, by = y + 2 * dy, bz = z + 2 * dz;
    return level->getMaterial(bx, by, bz) != Material::water && !level->isSolidRenderTile(bx, by, bz);
}

void TileRenderer::cutLiquidSide(int x, int y, int z, int face, float& bottom, float& top) {
    const int nx = x + Facing::STEP_X[face], nz = z + Facing::STEP_Z[face];
    Tile* tile = Tile::tiles[level->getTile(nx, y, nz)];
    if (!tile || tile->getRenderShape() != Tile::SHAPE_BLOCK || tile->getRenderLayer() != Tile::RENDERLAYER_OPAQUE)
        return;

    tile->updateShape(level, nx, y, nz);
    const bool isWide = face < Facing::WEST ? tile->xx0 <= 0 && tile->xx1 >= 1 : tile->zz0 <= 0 && tile->zz1 >= 1;
    const bool isTouching = face == Facing::NORTH   ? tile->zz1 >= 1
                            : face == Facing::SOUTH ? tile->zz0 <= 0
                            : face == Facing::WEST  ? tile->xx1 >= 1
                                                    : tile->xx0 <= 0;
    if (!isWide || !isTouching) return;

    if (tile->yy0 <= 0)
        bottom = tile->yy1;
    else if (tile->yy1 >= 1)
        top = tile->yy0;
}

bool TileRenderer::tesselateWaterInWorld(Tile* tt, int x, int y, int z) {
    bool up = tt->shouldRenderFace(level, x, y + 1, z, 1) && isLiquidSideSeen(x, y, z, Facing::UP);
    // Farmland is a little lower than the bottom of the water, but there is no gap to see
    bool down = tt->shouldRenderFace(level, x, y - 1, z, 0) && level->getTile(x, y - 1, z) != Tile::farmland->id &&
                isLiquidSideSeen(x, y, z, Facing::DOWN);

    bool dirs[4]; // static?
    dirs[0] = tt->shouldRenderFace(level, x, y, z - 1, 2) && isLiquidSideSeen(x, y, z, 2);
    dirs[1] = tt->shouldRenderFace(level, x, y, z + 1, 3) && isLiquidSideSeen(x, y, z, 3);
    dirs[2] = tt->shouldRenderFace(level, x - 1, y, z, 4) && isLiquidSideSeen(x, y, z, 4);
    dirs[3] = tt->shouldRenderFace(level, x + 1, y, z, 5) && isLiquidSideSeen(x, y, z, 5);

    if (!up && !down && !dirs[0] && !dirs[1] && !dirs[2] && !dirs[3]) return false;

    bool changed = false;

    const float yo0 = 0;
    const float yo1 = 1;

    const Material* m = tt->material;
    int data = level->getData(x, y, z);
    float h0 = getWaterHeight(x, y, z, m);
    float h1 = getWaterHeight(x, y, z + 1, m);
    float h2 = getWaterHeight(x + 1, y, z + 1, m);
    float h3 = getWaterHeight(x + 1, y, z, m);

    // renderFaceUp(tt, x, y, z, tt->getTexture(0));
    if (noCulling || up) {
        changed = true;
        int tex = tt->getTexture(1, data);
        float angle = (float)LiquidTile::getSlopeAngle(level, x, y, z, m);
        if (angle > -999) {
            tex = tt->getTexture(2, data);
        }
        int xt = (tex & 0xf) << 4;
        int yt = tex & 0xf0;

        float uc = (xt + 0.5f * 16) / 256.0f;
        float vc = (yt + 0.5f * 16) / 256.0f;
        if (angle < -999) {
            angle = 0;
        } else {
            uc = (xt + 1 * 16) / 256.0f;
            vc = (yt + 1 * 16) / 256.0f;
        }
        float s = (Mth::sin(angle) * 8) / 256.5f; // @attn: to get rid of "jitter" (caused
        float c = (Mth::cos(angle) * 8) / 256.5f; //  of fp rounding errors) in big oceans)

        // The surface is at many heights, but next to each other they get the same shade
        lightSide(tt, x, y, z, Facing::UP, 8 / 9.0f, 0xffffff);
        const Corner corners[4] = {
            {(float)x + 0, (float)y + h0, (float)z + 0, uc - c - s, vc - c + s},
            {(float)x + 0, (float)y + h1, (float)z + 1, uc - c + s, vc + c + s},
            {(float)x + 1, (float)y + h2, (float)z + 1, uc + c + s, vc + c - s},
            {(float)x + 1, (float)y + h3, (float)z + 0, uc + c - s, vc - c - s}
        };
        tesselateSide(corners);
    }

    if (noCulling || down) {
        lightSide(tt, x, y, z, Facing::DOWN, 1, 0xffffff);
        renderFaceDown(tt, (float)x, (float)y, (float)z, tt->getTexture(0));
        changed = true;
    }

    for (int face = 0; face < 4; face++) {
        int xt = x;
        int yt = y;
        int zt = z;

        if (face == 0) zt--;
        if (face == 1) zt++;
        if (face == 2) xt--;
        if (face == 3) xt++;

        int tex = tt->getTexture(face + 2, data);
        int xTex = (tex & 0xf) << 4;
        int yTex = tex & 0xf0;

        if (noCulling || dirs[face]) {
            float hh0;
            float hh1;
            float x0, z0, x1, z1;
            if (face == 0) {
                hh0 = h0;
                hh1 = h3;
                x0 = (float)(x);
                x1 = (float)(x + 1);
                z0 = (float)(z);
                z1 = (float)(z);
            } else if (face == 1) {
                hh0 = h2;
                hh1 = h1;
                x0 = (float)(x + 1);
                x1 = (float)(x);
                z0 = (float)(z + 1);
                z1 = (float)(z + 1);
            } else if (face == 2) {
                hh0 = h1;
                hh1 = h0;
                x0 = (float)(x);
                x1 = (float)(x);
                z0 = (float)(z + 1);
                z1 = (float)(z);
            } else {
                hh0 = h3;
                hh1 = h2;
                x0 = (float)(x + 1);
                x1 = (float)(x + 1);
                z0 = (float)(z);
                z1 = (float)(z + 1);
            }

            float bottom = 0, top = 1;
            cutLiquidSide(x, y, z, face + 2, bottom, top);
            hh0 = Mth::clamp(hh0, bottom, top);
            hh1 = Mth::clamp(hh1, bottom, top);
            if (hh0 <= bottom && hh1 <= bottom) continue;

            // Lies a little deeper than the side of the block next to it, but does not cover glass
            const int nextTile = level->getTile(xt, yt, zt);
            if (nextTile != 0) {
                const float gap = nextTile == Tile::glass->id ? -1 / 1024.0f : 1 / 1024.0f;
                x0 -= Facing::STEP_X[face + 2] * gap;
                x1 -= Facing::STEP_X[face + 2] * gap;
                z0 -= Facing::STEP_Z[face + 2] * gap;
                z1 -= Facing::STEP_Z[face + 2] * gap;
            }

            changed = true;
            float u0 = (xTex + 0 * 16) / 256.0f;
            float u1 = (xTex + 1 * 16 - 0.01f) / 256.0f;

            float v01 = (yTex + (1 - hh0) * 16) / 256.0f;
            float v02 = (yTex + (1 - hh1) * 16) / 256.0f;
            float v1 = (yTex + (1 - bottom) * 16 - 0.01f) / 256.0f;

            float yf = (float)y;
            lightSide(tt, x, y, z, face + 2, 1, 0xffffff);
            const Corner corners[4] = {
                {x0, yf + hh0, z0, u0, v01},
                {x1, yf + hh1, z1, u1, v02},
                {x1, yf + bottom, z1, u1, v1},
                {x0, yf + bottom, z0, u0, v1}
            };
            tesselateSide(corners);
        }
    }
    isSideLit = false;

    tt->yy0 = yo0;
    tt->yy1 = yo1;

    return changed;
}

float TileRenderer::getWaterHeight(int x, int y, int z, const Material* m) {
    int count = 0;
    float h = 0;
    for (int i = 0; i < 4; i++) {
        int xx = x - (i & 1);
        int yy = y;
        int zz = z - ((i >> 1) & 1);
        if (level->getMaterial(xx, yy + 1, zz) == m) {
            return 1;
        }
        const Material* tm = level->getMaterial(xx, yy, zz);
        if (tm == m) {
            int d = level->getData(xx, yy, zz);
            if (d >= 8 || d == 0) {
                h += (LiquidTile::getHeight(d)) * 10;
                count += 10;
            }
            h += LiquidTile::getHeight(d);
            count++;
        } else if (!tm->isSolid()) {
            h += 1;
            count++;
        }
    }
    return 1 - h / count;
}

void TileRenderer::renderBlock(Tile* tt, LevelSource* level, int x, int y, int z) {
    Tesselator& t = Tesselator::instance;
    t.begin();

    // The place of the block picks no turn of the texture here, it changes on the way
    t.addOffset(-0.5f, -0.5f, -0.5f);
    const CellLight center = tt->getLight(level, x, y, z);
    for (int face = 0; face < 6; ++face) {
        const float shade = SidePainter::getFaceLight(tt, face);
        t.color(shade, shade, shade);
        const int nextX = x + Facing::STEP_X[face], nextY = y + Facing::STEP_Y[face], nextZ = z + Facing::STEP_Z[face];
        const CellLight light = CellLight::brighter(center, tt->getLight(level, nextX, nextY, nextZ));
        t.light(HeldLight::add(light, Vec3(x + 0.5f, y + 0.5f, z + 0.5f)));
        renderFace(tt, 0, 0, 0, face, tt->getTexture(face));
    }
    t.addOffset(0.5f, 0.5f, 0.5f);
    t.draw();
}

bool TileRenderer::tesselateCactusInWorld(Tile* tt, int x, int y, int z) {
    const float inset = 1 / 16.0f;
    Tesselator& t = Tesselator::instance;

    const int color = tt->getColor(level, x, y, z);
    bool changed = false;
    for (int face = 0; face < 6; ++face) {
        const int dx = Facing::STEP_X[face], dz = Facing::STEP_Z[face];
        if (!noCulling && !tt->shouldRenderFace(level, x + dx, y + Facing::STEP_Y[face], z + dz, face)) continue;

        lightSide(tt, x, y, z, face, face <= Facing::UP ? 1 : 1 - inset, color);
        t.addOffset(-dx * inset, 0, -dz * inset);
        renderFace(tt, (float)x, (float)y, (float)z, face, tt->getTexture(level, x, y, z, face));
        t.addOffset(dx * inset, 0, dz * inset);
        changed = true;
    }
    isSideLit = false;
    return changed;
}

bool TileRenderer::tesselateFenceInWorld(FenceTile* tt, int x, int y, int z) {
    bool changed = true;

    float a = 6 / 16.0f;
    float b = 10 / 16.0f;
    tt->setShape(a, 0, a, b, 1, b);
    tesselateBlockInWorld(tt, x, y, z);

    bool vertical = false;
    bool horizontal = false;

    bool l = tt->connectsTo(level, x - 1, y, z);
    bool r = tt->connectsTo(level, x + 1, y, z);
    bool u = tt->connectsTo(level, x, y, z - 1);
    bool d = tt->connectsTo(level, x, y, z + 1);

    if (l || r) vertical = true;
    if (u || d) horizontal = true;

    if (!vertical && !horizontal) vertical = true;

    a = 7 / 16.0f;
    b = 9 / 16.0f;
    float h0 = 12 / 16.0f;
    float h1 = 15 / 16.0f;

    float x0 = l ? 0 : a;
    float x1 = r ? 1 : b;
    float z0 = u ? 0 : a;
    float z1 = d ? 1 : b;

    if (vertical) {
        tt->setShape(x0, h0, a, x1, h1, b);
        tesselateBlockInWorld(tt, x, y, z);
    }
    if (horizontal) {
        tt->setShape(a, h0, z0, b, h1, z1);
        tesselateBlockInWorld(tt, x, y, z);
    }

    h0 = 6 / 16.0f;
    h1 = 9 / 16.0f;
    if (vertical) {
        tt->setShape(x0, h0, a, x1, h1, b);
        tesselateBlockInWorld(tt, x, y, z);
    }
    if (horizontal) {
        tt->setShape(a, h0, z0, b, h1, z1);
        tesselateBlockInWorld(tt, x, y, z);
    }

    tt->setShape(0, 0, 0, 1, 1, 1);
    return changed;
}

bool TileRenderer::tesselateFenceGateInWorld(FenceGateTile* tt, int x, int y, int z) {
    bool changed = true;

    int data = level->getData(x, y, z);
    bool isOpen = FenceGateTile::isOpen(data);
    int direction = FenceGateTile::getDirection(data);

    const float h00 = 6 / 16.0f;
    const float h01 = 9 / 16.0f;
    const float h10 = 12 / 16.0f;
    const float h11 = 15 / 16.0f;
    const float h20 = 5 / 16.0f;
    const float h21 = 16 / 16.0f;

    // edge sticks
    if (direction == Direction::EAST || direction == Direction::WEST) {
        float x0 = 7 / 16.0f;
        float x1 = 9 / 16.0f;
        float z0 = 0 / 16.0f;
        float z1 = 2 / 16.0f;
        tt->setShape(x0, h20, z0, x1, h21, z1);
        tesselateBlockInWorld(tt, x, y, z);

        z0 = 14 / 16.0f;
        z1 = 16 / 16.0f;
        tt->setShape(x0, h20, z0, x1, h21, z1);
        tesselateBlockInWorld(tt, x, y, z);
    } else {
        float x0 = 0 / 16.0f;
        float x1 = 2 / 16.0f;
        float z0 = 7 / 16.0f;
        float z1 = 9 / 16.0f;
        tt->setShape(x0, h20, z0, x1, h21, z1);
        tesselateBlockInWorld(tt, x, y, z);

        x0 = 14 / 16.0f;
        x1 = 16 / 16.0f;
        tt->setShape(x0, h20, z0, x1, h21, z1);
        tesselateBlockInWorld(tt, x, y, z);
    }
    if (!isOpen) {
        if (direction == Direction::EAST || direction == Direction::WEST) {
            float x0 = 7 / 16.0f;
            float x1 = 9 / 16.0f;
            float z0 = 6 / 16.0f;
            float z1 = 8 / 16.0f;
            tt->setShape(x0, h00, z0, x1, h11, z1);
            tesselateBlockInWorld(tt, x, y, z);
            z0 = 8 / 16.0f;
            z1 = 10 / 16.0f;
            tt->setShape(x0, h00, z0, x1, h11, z1);
            tesselateBlockInWorld(tt, x, y, z);
            z0 = 10 / 16.0f;
            z1 = 14 / 16.0f;
            tt->setShape(x0, h00, z0, x1, h01, z1);
            tesselateBlockInWorld(tt, x, y, z);
            tt->setShape(x0, h10, z0, x1, h11, z1);
            tesselateBlockInWorld(tt, x, y, z);
            z0 = 2 / 16.0f;
            z1 = 6 / 16.0f;
            tt->setShape(x0, h00, z0, x1, h01, z1);
            tesselateBlockInWorld(tt, x, y, z);
            tt->setShape(x0, h10, z0, x1, h11, z1);
            tesselateBlockInWorld(tt, x, y, z);
        } else {
            float x0 = 6 / 16.0f;
            float x1 = 8 / 16.0f;
            float z0 = 7 / 16.0f;
            float z1 = 9 / 16.0f;
            tt->setShape(x0, h00, z0, x1, h11, z1);
            tesselateBlockInWorld(tt, x, y, z);
            x0 = 8 / 16.0f;
            x1 = 10 / 16.0f;
            tt->setShape(x0, h00, z0, x1, h11, z1);
            tesselateBlockInWorld(tt, x, y, z);
            x0 = 10 / 16.0f;
            x1 = 14 / 16.0f;
            tt->setShape(x0, h00, z0, x1, h01, z1);
            tesselateBlockInWorld(tt, x, y, z);
            tt->setShape(x0, h10, z0, x1, h11, z1);
            tesselateBlockInWorld(tt, x, y, z);
            x0 = 2 / 16.0f;
            x1 = 6 / 16.0f;
            tt->setShape(x0, h00, z0, x1, h01, z1);
            tesselateBlockInWorld(tt, x, y, z);
            tt->setShape(x0, h10, z0, x1, h11, z1);
            tesselateBlockInWorld(tt, x, y, z);
        }
    } else {
        if (direction == Direction::EAST) {

            const float z00 = 0 / 16.0f;
            const float z01 = 2 / 16.0f;
            const float z10 = 14 / 16.0f;
            const float z11 = 16 / 16.0f;

            const float x0 = 9 / 16.0f;
            const float x1 = 13 / 16.0f;
            const float x2 = 15 / 16.0f;

            tt->setShape(x1, h00, z00, x2, h11, z01);
            tesselateBlockInWorld(tt, x, y, z);
            tt->setShape(x1, h00, z10, x2, h11, z11);
            tesselateBlockInWorld(tt, x, y, z);

            tt->setShape(x0, h00, z00, x1, h01, z01);
            tesselateBlockInWorld(tt, x, y, z);
            tt->setShape(x0, h00, z10, x1, h01, z11);
            tesselateBlockInWorld(tt, x, y, z);

            tt->setShape(x0, h10, z00, x1, h11, z01);
            tesselateBlockInWorld(tt, x, y, z);
            tt->setShape(x0, h10, z10, x1, h11, z11);
            tesselateBlockInWorld(tt, x, y, z);
        } else if (direction == Direction::WEST) {
            const float z00 = 0 / 16.0f;
            const float z01 = 2 / 16.0f;
            const float z10 = 14 / 16.0f;
            const float z11 = 16 / 16.0f;

            const float x0 = 1 / 16.0f;
            const float x1 = 3 / 16.0f;
            const float x2 = 7 / 16.0f;

            tt->setShape(x0, h00, z00, x1, h11, z01);
            tesselateBlockInWorld(tt, x, y, z);
            tt->setShape(x0, h00, z10, x1, h11, z11);
            tesselateBlockInWorld(tt, x, y, z);

            tt->setShape(x1, h00, z00, x2, h01, z01);
            tesselateBlockInWorld(tt, x, y, z);
            tt->setShape(x1, h00, z10, x2, h01, z11);
            tesselateBlockInWorld(tt, x, y, z);

            tt->setShape(x1, h10, z00, x2, h11, z01);
            tesselateBlockInWorld(tt, x, y, z);
            tt->setShape(x1, h10, z10, x2, h11, z11);
            tesselateBlockInWorld(tt, x, y, z);
        } else if (direction == Direction::SOUTH) {

            const float x00 = 0 / 16.0f;
            const float x01 = 2 / 16.0f;
            const float x10 = 14 / 16.0f;
            const float x11 = 16 / 16.0f;

            const float z0 = 9 / 16.0f;
            const float z1 = 13 / 16.0f;
            const float z2 = 15 / 16.0f;

            tt->setShape(x00, h00, z1, x01, h11, z2);
            tesselateBlockInWorld(tt, x, y, z);
            tt->setShape(x10, h00, z1, x11, h11, z2);
            tesselateBlockInWorld(tt, x, y, z);

            tt->setShape(x00, h00, z0, x01, h01, z1);
            tesselateBlockInWorld(tt, x, y, z);
            tt->setShape(x10, h00, z0, x11, h01, z1);
            tesselateBlockInWorld(tt, x, y, z);

            tt->setShape(x00, h10, z0, x01, h11, z1);
            tesselateBlockInWorld(tt, x, y, z);
            tt->setShape(x10, h10, z0, x11, h11, z1);
            tesselateBlockInWorld(tt, x, y, z);
        } else if (direction == Direction::NORTH) {
            const float x00 = 0 / 16.0f;
            const float x01 = 2 / 16.0f;
            const float x10 = 14 / 16.0f;
            const float x11 = 16 / 16.0f;

            const float z0 = 1 / 16.0f;
            const float z1 = 3 / 16.0f;
            const float z2 = 7 / 16.0f;

            tt->setShape(x00, h00, z0, x01, h11, z1);
            tesselateBlockInWorld(tt, x, y, z);
            tt->setShape(x10, h00, z0, x11, h11, z1);
            tesselateBlockInWorld(tt, x, y, z);

            tt->setShape(x00, h00, z1, x01, h01, z2);
            tesselateBlockInWorld(tt, x, y, z);
            tt->setShape(x10, h00, z1, x11, h01, z2);
            tesselateBlockInWorld(tt, x, y, z);

            tt->setShape(x00, h10, z1, x01, h11, z2);
            tesselateBlockInWorld(tt, x, y, z);
            tt->setShape(x10, h10, z1, x11, h11, z2);
            tesselateBlockInWorld(tt, x, y, z);
        }
    }

    tt->setShape(0, 0, 0, 1, 1, 1);
    return changed;
}

bool TileRenderer::tesselateBedInWorld(Tile* tt, int x, int y, int z) {
    int data = level->getData(x, y, z);
    int direction = BedTile::getDirection(data);
    bool isHead = BedTile::isHeadPiece(data);

    // render wooden underside
    {
        const float height = 3.0f / 16.0f;
        lightSide(tt, x, y, z, Facing::DOWN, 1 - height, 0xffffff);
        int tex = tt->getTexture(level, x, y, z, Facing::DOWN);

        int xt = (tex & 0xf) << 4;
        int yt = tex & 0xf0;

        float u0 = (xt) / 256.0f;
        float u1 = (xt + 16 - 0.01f) / 256.0f;
        float v0 = (yt) / 256.0f;
        float v1 = (yt + 16 - 0.01f) / 256.0f;

        float x0 = x + tt->xx0;
        float x1 = x + tt->xx1;
        float y0 = y + tt->yy0 + height;
        float z0 = z + tt->zz0;
        float z1 = z + tt->zz1;

        const Corner corners[4] = {
            {x0, y0, z1, u0, v1}, {x0, y0, z0, u0, v0}, {x1, y0, z0, u1, v0}, {x1, y0, z1, u1, v1}
        };
        tesselateSide(corners);
    }

    // render bed top

    lightSide(tt, x, y, z, Facing::UP, tt->yy1, 0xffffff);

    int tex = tt->getTexture(level, x, y, z, Facing::UP);

    int xt = (tex & 0xf) << 4;
    int yt = tex & 0xf0;

    float u0 = (xt) / 256.0f;
    float u1 = (xt + 16) / 256.0f;
    float v0 = (yt) / 256.0f;
    float v1 = (yt + 16) / 256.0f;

    // Default is west
    float topLeftU = u0;
    float topRightU = u1;
    float topLeftV = v0;
    float topRightV = v0;
    float bottomLeftU = u0;
    float bottomRightU = u1;
    float bottomLeftV = v1;
    float bottomRightV = v1;

    if (direction == Direction::SOUTH) {
        // rotate 90 degrees clockwise
        topRightU = u0;
        topLeftV = v1;
        bottomLeftU = u1;
        bottomRightV = v0;
    } else if (direction == Direction::NORTH) {
        // rotate 90 degrees counter-clockwise
        topLeftU = u1;
        topRightV = v1;
        bottomRightU = u0;
        bottomLeftV = v0;
    } else if (direction == Direction::EAST) {
        // rotate 180 degrees
        topLeftU = u1;
        topRightV = v1;
        bottomRightU = u0;
        bottomLeftV = v0;
        topRightU = u0;
        topLeftV = v1;
        bottomLeftU = u1;
        bottomRightV = v0;
    }

    float x0 = x + tt->xx0;
    float x1 = x + tt->xx1;
    float y1 = y + tt->yy1;
    float z0 = z + tt->zz0;
    float z1 = z + tt->zz1;

    const Corner corners[4] = {
        {x1, y1, z1, bottomLeftU, bottomLeftV},
        {x1, y1, z0, topLeftU, topLeftV},
        {x0, y1, z0, topRightU, topRightV},
        {x0, y1, z1, bottomRightU, bottomRightV}
    };
    tesselateSide(corners);

    // determine which edge to skip (the one between foot and head piece)
    int skipEdge = Direction::DIRECTION_FACING[direction];
    if (isHead) {
        skipEdge = Direction::DIRECTION_FACING[Direction::DIRECTION_OPPOSITE[direction]];
    }
    // and which edge to x-flip
    int flipEdge = Facing::WEST;
    switch (direction) {
    case Direction::NORTH: break;
    case Direction::SOUTH: flipEdge = Facing::EAST; break;
    case Direction::EAST: flipEdge = Facing::NORTH; break;
    case Direction::WEST: flipEdge = Facing::SOUTH; break;
    }

    for (int face = Facing::NORTH; face <= Facing::EAST; ++face) {
        if (face == skipEdge) continue;
        if (!noCulling && !tt->shouldRenderFace(level, x + Facing::STEP_X[face], y, z + Facing::STEP_Z[face], face))
            continue;

        lightSide(tt, x, y, z, face, getDepth(tt, face), 0xffffff);
        xFlipTexture = flipEdge == face;
        renderFace(tt, (float)x, (float)y, (float)z, face, tt->getTexture(level, x, y, z, face));
    }
    xFlipTexture = false;
    isSideLit = false;
    return true;
}

bool TileRenderer::tesselateStairsInWorld(StairTile* tt, int x, int y, int z) {

    tt->setBaseShape(level, x, y, z);
    tesselateBlockInWorld(tt, x, y, z);

    bool checkInnerPiece = tt->setStepShape(level, x, y, z);
    tesselateBlockInWorld(tt, x, y, z);

    if (checkInnerPiece) {
        if (tt->setInnerPieceShape(level, x, y, z)) {
            tesselateBlockInWorld(tt, x, y, z);
        }
    }

    //        setShape(0, 0, 0, 1, 1, 1);
    return true;
}

bool TileRenderer::tesselateDoorInWorld(Tile* tt, int x, int y, int z) {
    for (int face = 0; face < 6; ++face) {
        lightSide(tt, x, y, z, face, getDepth(tt, face), 0xffffff);
        // Less than 0: flipped
        const int tex = tt->getTexture(level, x, y, z, face);
        xFlipTexture = face >= Facing::NORTH && tex < 0;
        renderFace(tt, (float)x, (float)y, (float)z, face, xFlipTexture ? -tex : tex);
    }
    xFlipTexture = false;
    isSideLit = false;
    return true;
}

bool TileRenderer::tesselateRowInWorld(Tile* tt, int x, int y, int z) {
    lightTile(tt, x, y, z);
    tesselateRowTexture(tt, level->getData(x, y, z), float(x), y - 1 / 16.0f, float(z));
    return true;
}

// Gives the corners of a side new places on the texture, as 0.11 does
void TileRenderer::turnTexture(Tile* tt, float x, float y, float z, int face, int tex, Corner* corners) {
    const int turn = tt->getTextureTurn(face, Mth::floor(x), Mth::floor(y), Mth::floor(z));
    if (turn == 0) return;

    const bool isLevel = face <= Facing::UP;
    const bool isAlongZ = face >= Facing::WEST;
    // Of the two sides of an axis one shows the texture mirrored, and a turn goes the other way
    const bool isOpposite = face == Facing::UP || face == Facing::SOUTH || face == Facing::WEST;
    const float acrossSum = isAlongZ ? tt->zz0 + tt->zz1 : tt->xx0 + tt->xx1;
    const float downSum = isLevel ? 1 : tt->yy0 + tt->yy1;

    for (int i = 0; i < 4; ++i) {
        const float across = isAlongZ ? corners[i].z - z : corners[i].x - x;
        const float down = isLevel ? corners[i].z - z : corners[i].y - y;
        float u, v;
        if (turn == 3) {
            u = 1 - (isLevel || isOpposite ? across : acrossSum - across);
            v = isLevel ? 1 - down : down;
        } else if ((turn == 1) == isOpposite) {
            u = downSum - down;
            v = 1 - across;
            if (isLevel) u = down;
        } else {
            u = 1 - (isLevel ? down : downSum - down);
            v = across;
        }
        corners[i].u = ((tex & 0xf) * 16 + Mth::clamp(u * 16, 0.0f, 15.99f)) / 256;
        corners[i].v = ((tex & 0xf0) + Mth::clamp(v * 16, 0.0f, 15.99f)) / 256;
    }
}

void TileRenderer::renderFaceDown(Tile* tt, float x, float y, float z, int tex) {
    if (fixedTexture >= 0) tex = fixedTexture;
    int xt = (tex & 0xf) << 4;
    int yt = tex & 0xf0;

    float u0 = (xt + tt->xx0 * 16) / 256.0f;
    float u1 = (xt + tt->xx1 * 16 - 0.01f) / 256.0f;
    float v0 = (yt + tt->zz0 * 16) / 256.0f;
    float v1 = (yt + tt->zz1 * 16 - 0.01f) / 256.0f;

    if (tt->xx0 < 0 || tt->xx1 > 1) {
        u0 = (xt + 0 * 15.99f) / 256.0f;
        u1 = (xt + 1 * 15.99f) / 256.0f;
    }
    if (tt->zz0 < 0 || tt->zz1 > 1) {
        v0 = (yt + 0 * 15.99f) / 256.0f;
        v1 = (yt + 1 * 15.99f) / 256.0f;
    }

    float x0 = x + tt->xx0;
    float x1 = x + tt->xx1;
    float y0 = y + tt->yy0;
    float z0 = z + tt->zz0;
    float z1 = z + tt->zz1;

    Corner corners[4] = {{x0, y0, z1, u0, v1}, {x0, y0, z0, u0, v0}, {x1, y0, z0, u1, v0}, {x1, y0, z1, u1, v1}};
    turnTexture(tt, x, y, z, Facing::DOWN, tex, corners);
    tesselateSide(corners);
}

void TileRenderer::renderFaceUp(Tile* tt, float x, float y, float z, int tex) {
    if (fixedTexture >= 0) tex = fixedTexture;
    int xt = (tex & 0xf) << 4;
    int yt = tex & 0xf0;

    float u0 = (xt + tt->xx0 * 16) / 256.0f;
    float u1 = (xt + tt->xx1 * 16 - 0.01f) / 256.0f;
    float v0 = (yt + tt->zz0 * 16) / 256.0f;
    float v1 = (yt + tt->zz1 * 16 - 0.01f) / 256.0f;

    if (tt->xx0 < 0 || tt->xx1 > 1) {
        u0 = (xt + 0 * 15.99f) / 256.0f;
        u1 = (xt + 1 * 15.99f) / 256.0f;
    }
    if (tt->zz0 < 0 || tt->zz1 > 1) {
        v0 = (yt + 0 * 15.99f) / 256.0f;
        v1 = (yt + 1 * 15.99f) / 256.0f;
    }

    float x0 = x + tt->xx0;
    float x1 = x + tt->xx1;
    float y1 = y + tt->yy1;
    float z0 = z + tt->zz0;
    float z1 = z + tt->zz1;

    Corner corners[4] = {{x1, y1, z1, u1, v1}, {x1, y1, z0, u1, v0}, {x0, y1, z0, u0, v0}, {x0, y1, z1, u0, v1}};
    turnTexture(tt, x, y, z, Facing::UP, tex, corners);
    tesselateSide(corners);
}

void TileRenderer::renderNorth(Tile* tt, float x, float y, float z, int tex) {
    if (fixedTexture >= 0) tex = fixedTexture;
    int xt = (tex & 0xf) << 4;
    int yt = tex & 0xf0;
    float u0 = (xt + tt->xx0 * 16) / 256.0f;
    float u1 = (xt + tt->xx1 * 16 - 0.01f) / 256.0f;
    float v0 = (yt + 16 - tt->yy1 * 16) / 256.0f;
    float v1 = (yt + 16 - tt->yy0 * 16 - 0.01f) / 256.0f;
    if (xFlipTexture) {
        float tmp = u0;
        u0 = u1;
        u1 = tmp;
    }

    if (tt->xx0 < 0 || tt->xx1 > 1) {
        u0 = (xt + 0 * 15.99f) / 256.0f;
        u1 = (xt + 1 * 15.99f) / 256.0f;
    }
    if (tt->yy0 < 0 || tt->yy1 > 1) {
        v0 = (yt + 0 * 15.99f) / 256.0f;
        v1 = (yt + 1 * 15.99f) / 256.0f;
    }

    float x0 = x + tt->xx0;
    float x1 = x + tt->xx1;
    float y0 = y + tt->yy0;
    float y1 = y + tt->yy1;
    float z0 = z + tt->zz0;

    Corner corners[4] = {{x0, y1, z0, u1, v0}, {x1, y1, z0, u0, v0}, {x1, y0, z0, u0, v1}, {x0, y0, z0, u1, v1}};
    turnTexture(tt, x, y, z, Facing::NORTH, tex, corners);
    tesselateSide(corners);
}

void TileRenderer::renderSouth(Tile* tt, float x, float y, float z, int tex) {
    if (fixedTexture >= 0) tex = fixedTexture;
    int xt = (tex & 0xf) << 4;
    int yt = tex & 0xf0;

    float u0 = (xt + tt->xx0 * 16) / 256.0f;
    float u1 = (xt + tt->xx1 * 16 - 0.01f) / 256.0f;
    float v0 = (yt + 16 - tt->yy1 * 16) / 256.0f;
    float v1 = (yt + 16 - tt->yy0 * 16 - 0.01f) / 256.0f;
    if (xFlipTexture) {
        float tmp = u0;
        u0 = u1;
        u1 = tmp;
    }

    if (tt->xx0 < 0 || tt->xx1 > 1) {
        u0 = (xt + 0 * 15.99f) / 256.0f;
        u1 = (xt + 1 * 15.99f) / 256.0f;
    }
    if (tt->yy0 < 0 || tt->yy1 > 1) {
        v0 = (yt + 0 * 15.99f) / 256.0f;
        v1 = (yt + 1 * 15.99f) / 256.0f;
    }

    float x0 = x + tt->xx0;
    float x1 = x + tt->xx1;
    float y0 = y + tt->yy0;
    float y1 = y + tt->yy1;
    float z1 = z + tt->zz1;

    Corner corners[4] = {{x0, y1, z1, u0, v0}, {x0, y0, z1, u0, v1}, {x1, y0, z1, u1, v1}, {x1, y1, z1, u1, v0}};
    turnTexture(tt, x, y, z, Facing::SOUTH, tex, corners);
    tesselateSide(corners);
}

void TileRenderer::renderWest(Tile* tt, float x, float y, float z, int tex) {
    if (fixedTexture >= 0) tex = fixedTexture;
    int xt = (tex & 0xf) << 4;
    int yt = tex & 0xf0;

    float u0 = (xt + tt->zz0 * 16) / 256.0f;
    float u1 = (xt + tt->zz1 * 16 - 0.01f) / 256.0f;
    float v0 = (yt + 16 - tt->yy1 * 16) / 256.0f;
    float v1 = (yt + 16 - tt->yy0 * 16 - 0.01f) / 256.0f;
    if (xFlipTexture) {
        float tmp = u0;
        u0 = u1;
        u1 = tmp;
    }

    if (tt->zz0 < 0 || tt->zz1 > 1) {
        u0 = (xt + 0 * 15.99f) / 256.0f;
        u1 = (xt + 1 * 15.99f) / 256.0f;
    }
    if (tt->yy0 < 0 || tt->yy1 > 1) {
        v0 = (yt + 0 * 15.99f) / 256.0f;
        v1 = (yt + 1 * 15.99f) / 256.0f;
    }

    float x0 = x + tt->xx0;
    float y0 = y + tt->yy0;
    float y1 = y + tt->yy1;
    float z0 = z + tt->zz0;
    float z1 = z + tt->zz1;

    Corner corners[4] = {{x0, y1, z1, u1, v0}, {x0, y1, z0, u0, v0}, {x0, y0, z0, u0, v1}, {x0, y0, z1, u1, v1}};
    turnTexture(tt, x, y, z, Facing::WEST, tex, corners);
    tesselateSide(corners);
}

void TileRenderer::renderEast(Tile* tt, float x, float y, float z, int tex) {
    if (fixedTexture >= 0) tex = fixedTexture;
    int xt = (tex & 0xf) << 4;
    int yt = tex & 0xf0;

    float u0 = (xt + tt->zz0 * 16) / 256.0f;
    float u1 = (xt + tt->zz1 * 16 - 0.01f) / 256.0f;
    float v0 = (yt + 16 - tt->yy1 * 16) / 256.0f;
    float v1 = (yt + 16 - tt->yy0 * 16 - 0.01f) / 256.0f;
    if (xFlipTexture) {
        float tmp = u0;
        u0 = u1;
        u1 = tmp;
    }

    if (tt->zz0 < 0 || tt->zz1 > 1) {
        u0 = (xt + 0 * 15.99f) / 256.0f;
        u1 = (xt + 1 * 15.99f) / 256.0f;
    }
    if (tt->yy0 < 0 || tt->yy1 > 1) {
        v0 = (yt + 0 * 15.99f) / 256.0f;
        v1 = (yt + 1 * 15.99f) / 256.0f;
    }

    float x1 = x + tt->xx1;
    float y0 = y + tt->yy0;
    float y1 = y + tt->yy1;
    float z0 = z + tt->zz0;
    float z1 = z + tt->zz1;

    Corner corners[4] = {{x1, y0, z1, u0, v1}, {x1, y0, z0, u1, v1}, {x1, y1, z0, u1, v0}, {x1, y1, z1, u0, v0}};
    turnTexture(tt, x, y, z, Facing::EAST, tex, corners);
    tesselateSide(corners);
}

void TileRenderer::renderTile(Tile* tile, int data) {
    Tesselator& t = Tesselator::instance;

    t.color(0xff, 0xff, 0xff);
    int shape = tile->getRenderShape();

    if (shape == Tile::SHAPE_BLOCK) {
        tile->updateDefaultShape();
        t.addOffset(-0.5f, -0.5f, -0.5f);
        t.begin();
        renderFaceDown(tile, 0, 0, 0, tile->getTexture(0, data));
        renderFaceUp(tile, 0, 0, 0, tile->getTexture(1, data));
        renderNorth(tile, 0, 0, 0, tile->getTexture(2, data));
        renderSouth(tile, 0, 0, 0, tile->getTexture(3, data));
        renderWest(tile, 0, 0, 0, tile->getTexture(4, data));
        renderEast(tile, 0, 0, 0, tile->getTexture(5, data));
        t.draw();

        t.addOffset(0.5f, 0.5f, 0.5f);

    } else if (shape == Tile::SHAPE_CROSS_TEXTURE) {
        t.begin();
        tesselateCrossTexture(tile, data, -0.5f, -0.5f, -0.5f);
        t.draw();
    } else if (shape == Tile::SHAPE_STEM) {
        t.begin();
        tile->updateDefaultShape();
        tesselateStemTexture(tile, data, tile->yy1, -0.5f, -0.5f, -0.5f);
        t.draw();
    } else if (shape == Tile::SHAPE_CACTUS) {
        tile->updateDefaultShape();
        t.offset(-0.5f, -0.5f, -0.5f);
        float s = 1 / 16.0f;
        t.begin();
        renderFaceDown(tile, 0, 0, 0, tile->getTexture(0));
        renderFaceUp(tile, 0, 0, 0, tile->getTexture(1));
        t.addOffset(0, 0, s);
        renderNorth(tile, 0, 0, 0, tile->getTexture(2));
        t.addOffset(0, 0, -s);
        t.addOffset(0, 0, -s);
        renderSouth(tile, 0, 0, 0, tile->getTexture(3));
        t.addOffset(0, 0, s);
        t.addOffset(s, 0, 0);
        renderWest(tile, 0, 0, 0, tile->getTexture(4));
        t.addOffset(-s, 0, 0);
        t.addOffset(-s, 0, 0);
        renderEast(tile, 0, 0, 0, tile->getTexture(5));
        t.addOffset(s, 0, 0);
        t.draw();
        t.offset(0, 0, 0); //0.5f, 0.5f, 0.5f);
    } else if (shape == Tile::SHAPE_ROWS) {
        t.begin();
        t.normal(0, -1, 0);
        tesselateRowTexture(tile, data, -0.5f, -0.5f, -0.5f);
        //}  else if (shape == Tile::SHAPE_TORCH) {
        ////    t.begin();
        ////    t.normal(0, -1, 0);
        ////    tesselateTorch(tile, -0.5f, -0.5f, -0.5f, 0, 0);
        ////    t.end();
    } else if (shape == Tile::SHAPE_ENTITYTILE_ANIMATED) {
        glColor4f2(1, 1, 1, 1);
        EntityTileRenderer::instance->render();
        //glEnable(GL_RESCALE_NORMAL);
    } else if (shape == Tile::SHAPE_STAIRS) {
        t.addOffset(-0.5f, -0.5f, -0.5f);
        t.begin();
        for (int i = 0; i < 2; i++) {
            if (i == 0) tile->setShape(0, 0, 0, 1, 1, 0.5f);
            if (i == 1) tile->setShape(0, 0, 0.5f, 1, 0.5f, 1);

            renderFaceDown(tile, 0, 0, 0, tile->getTexture(0));
            renderFaceUp(tile, 0, 0, 0, tile->getTexture(1));
            renderNorth(tile, 0, 0, 0, tile->getTexture(2));
            renderSouth(tile, 0, 0, 0, tile->getTexture(3));
            renderWest(tile, 0, 0, 0, tile->getTexture(4));
            renderEast(tile, 0, 0, 0, tile->getTexture(5));
        }
        t.draw();
        t.addOffset(0.5f, 0.5f, 0.5f);
    } else if (shape == Tile::SHAPE_FENCE) {
        t.addOffset(-0.5f, -0.5f, -0.5f);
        t.begin();
        for (int i = 0; i < 4; i++) {
            float w = 2 / 16.0f;
            if (i == 0) tile->setShape(0.5f - w, 0, 0, 0.5f + w, 1, w * 2);
            if (i == 1) tile->setShape(0.5f - w, 0, 1 - w * 2, 0.5f + w, 1, 1);
            w = 1 / 16.0f;
            if (i == 2) tile->setShape(0.5f - w, 1 - w * 3, -w * 2, 0.5f + w, 1 - w, 1 + w * 2);
            if (i == 3) tile->setShape(0.5f - w, 0.5f - w * 3, -w * 2, 0.5f + w, 0.5f - w, 1 + w * 2);

            renderFaceDown(tile, 0, 0, 0, tile->getTexture(0));
            renderFaceUp(tile, 0, 0, 0, tile->getTexture(1));
            renderNorth(tile, 0, 0, 0, tile->getTexture(2));
            renderSouth(tile, 0, 0, 0, tile->getTexture(3));
            renderWest(tile, 0, 0, 0, tile->getTexture(4));
            renderEast(tile, 0, 0, 0, tile->getTexture(5));
        }
        t.draw();
        t.addOffset(0.5f, 0.5f, 0.5f);
        tile->setShape(0, 0, 0, 1, 1, 1);
    } else if (shape == Tile::SHAPE_FENCE_GATE) {
        t.addOffset(-0.5f, -0.5f, -0.5f);
        t.begin();
        for (int i = 0; i < 3; i++) {
            float w = 1 / 16.0f;
            if (i == 0) tile->setShape(0.5f - w, .3f, 0, 0.5f + w, 1, w * 2);
            if (i == 1) tile->setShape(0.5f - w, .3f, 1 - w * 2, 0.5f + w, 1, 1);
            if (i == 2) tile->setShape(0.5f - w, .5f, w * 2, 0.5f + w, 1 - w, 1 - w * 2);

            renderFaceUp(tile, 0, 0, 0, tile->getTexture(0));
            renderFaceDown(tile, 0, 0, 0, tile->getTexture(1));
            renderNorth(tile, 0, 0, 0, tile->getTexture(2));
            renderSouth(tile, 0, 0, 0, tile->getTexture(3));
            renderWest(tile, 0, 0, 0, tile->getTexture(4));
            renderEast(tile, 0, 0, 0, tile->getTexture(5));
        }
        t.draw();
        t.addOffset(0.5f, 0.5f, 0.5f);
        tile->setShape(0, 0, 0, 1, 1, 1);
    }
}

bool TileRenderer::canRender(int renderShape) {
    if (renderShape == Tile::SHAPE_BLOCK) return true;
    if (renderShape == Tile::SHAPE_CACTUS) return true;
    if (renderShape == Tile::SHAPE_STAIRS) return true;
    if (renderShape == Tile::SHAPE_FENCE) return true;
    if (renderShape == Tile::SHAPE_FENCE_GATE) return true;
    if (renderShape == Tile::SHAPE_ENTITYTILE_ANIMATED) return true;
    //if (renderShape == Tile::SHAPE_CROSS_TEXTURE) return true;

    return false;
}

void TileRenderer::renderGuiBox(Tile* tile, int data, float light, float alpha, float zOffset) {
    Tesselator& t = Tesselator::instance;
    // What shines has no dark sides
    const bool isLit = Tile::lightEmission[tile->id] > 0;
    t.shadedColor(tile->getColor(data), light, alpha);
    renderFaceUp(tile, 0, 0, zOffset, tile->getTexture(Facing::UP, data));
    t.shadedColor(tile->getColor(data), isLit ? light : light * GuiSouthShade, alpha);
    renderSouth(tile, 0, 0, zOffset, tile->getTexture(Facing::SOUTH, data));
    t.shadedColor(tile->getColor(data), isLit ? light : light * GuiWestShade, alpha);
    renderWest(tile, 0, 0, zOffset, tile->getTexture(Facing::WEST, data));
}

void TileRenderer::renderGuiTile(Tile* tile, int data, float light, float alpha) {
    // Boxes go from the far one to the near one: there is no depth test
    const auto box = [&](float x0, float y0, float z0, float x1, float y1, float z1, float zOffset = 0) {
        tile->setShape(x0, y0, z0, x1, y1, z1);
        renderGuiBox(tile, data, light, alpha, zOffset);
    };
    const float px = 1 / 16.0f;

    const int shape = tile->getRenderShape();
    if (shape == Tile::SHAPE_STAIRS) {
        box(0, 0, 0, 1, 1, 0.5f);
        box(0, 0, 0.5f, 1, 0.5f, 1);
    } else if (shape == Tile::SHAPE_FENCE) {
        const auto bars = [&](float z0, float z1, float zOffset) {
            box(7 * px, 5 * px, z0 * px, 9 * px, 7 * px, z1 * px, zOffset);
            box(7 * px, 13 * px, z0 * px, 9 * px, 15 * px, z1 * px, zOffset);
        };
        bars(14, 16, -1); // the bars stick out of the block
        box(6 * px, 0, 0, 10 * px, 1, 4 * px);
        bars(4, 12, 0);
        box(6 * px, 0, 12 * px, 10 * px, 1, 1);
        bars(0, 2, 1);
    } else if (shape == Tile::SHAPE_FENCE_GATE) {
        box(7 * px, 0.3f, 0, 9 * px, 1, 2 * px);
        box(7 * px, 0.5f, 2 * px, 9 * px, 15 * px, 14 * px);
        box(7 * px, 0.3f, 14 * px, 9 * px, 1, 1);
    } else if (shape == Tile::SHAPE_CACTUS) {
        // The spines are at the edge of the texture, so the sides are full size and closer to the middle
        Tesselator& t = Tesselator::instance;
        t.shadedColor(tile->getColor(data), light, alpha);
        renderFaceUp(tile, 0, 0, 0, tile->getTexture(Facing::UP));
        t.shadedColor(tile->getColor(data), light * GuiSouthShade, alpha);
        renderSouth(tile, 0, 0, -px, tile->getTexture(Facing::SOUTH));
        t.shadedColor(tile->getColor(data), light * GuiWestShade, alpha);
        renderWest(tile, px, 0, 0, tile->getTexture(Facing::WEST));
        return;
    } else {
        tile->updateDefaultShape();
        renderGuiBox(tile, data, light, alpha);
        return;
    }
    tile->setShape(0, 0, 0, 1, 1, 1);
}

bool TileRenderer::tesselateThinFenceInWorld(ThinFenceTile* tt, int x, int y, int z) {
    Tesselator& t = Tesselator::instance;

    lightTile(tt, x, y, z);

    int tex = 0;
    int edgeTex = 0;

    if (fixedTexture >= 0) {
        tex = fixedTexture;
        edgeTex = fixedTexture;
    } else {
        int data = level->getData(x, y, z);
        tex = tt->getTexture(0, data);
        edgeTex = tt->getEdgeTexture();
    }

    const int xt = (tex & 0xf) << 4;
    const int yt = tex & 0xf0;
    float u0 = (xt) / 256.0f;
    const float u1 = (xt + 7.99f) / 256.0f;
    const float u2 = (xt + 15.99f) / 256.0f;
    const float v0 = (yt) / 256.0f;
    const float v2 = (yt + 15.99f) / 256.0f;

    const int xet = (edgeTex & 0xf) << 4;
    const int yet = edgeTex & 0xf0;

    const float iu0 = (xet + 7) / 256.0f;
    const float iu1 = (xet + 8.99f) / 256.0f;
    const float iv0 = (yet) / 256.0f;
    const float iv1 = (yet + 8) / 256.0f;
    const float iv2 = (yet + 15.99f) / 256.0f;

    const float x0 = (float)x;
    const float x1 = x0 + .5f;
    const float x2 = x0 + 1;
    const float y0 = (float)y + 0.001f;
    const float y1 = y0 + 1 - 0.002f;
    const float z0 = (float)z;
    const float z1 = z0 + .5f;
    const float z2 = z0 + 1;
    const float ix0 = x0 + .5f - 1.0f / 16.0f;
    const float ix1 = x0 + .5f + 1.0f / 16.0f;
    const float iz0 = z0 + .5f - 1.0f / 16.0f;
    const float iz1 = z0 + .5f + 1.0f / 16.0f;

    const bool n = tt->attachsTo(level->getTile(x, y, z - 1));
    const bool s = tt->attachsTo(level->getTile(x, y, z + 1));
    const bool w = tt->attachsTo(level->getTile(x - 1, y, z));
    const bool e = tt->attachsTo(level->getTile(x + 1, y, z));

    const bool up = tt->shouldRenderFace(level, x, y + 1, z, Facing::UP);
    const bool down = tt->shouldRenderFace(level, x, y - 1, z, Facing::DOWN);

    // Whether the pane above or below does not cover this half
    const auto isOpen = [&](int dx, int dy, int dz) {
        if (y + dy < 1 || y + dy > 127 || !level->isEmptyTile(x + dx, y + dy, z + dz)) return false;
        const auto attaches = [&](int dx, int dz) { return tt->attachsTo(level->getTile(x + dx, y + dy, z + dz)); };
        // One without neighbours goes to all sides
        const bool isCross = !attaches(-1, 0) && !attaches(1, 0) && !attaches(0, -1) && !attaches(0, 1);
        return !isCross || level->getTile(x, y + dy, z) != tt->id;
    };

    const float noZFightingOffset = 0.01f;

    const bool isGlass = sidePattern && tt == Tile::thinGlass;
    if (isGlass) tesselateGlassPane(*tt, x, y, z, n, s, w, e);

    if ((w && e) || (!w && !e && !n && !s)) {
        if (!isGlass) {
            t.vertexUV(x0, y1, z1, u0, v0);
            t.vertexUV(x0, y0, z1, u0, v2);
            t.vertexUV(x2, y0, z1, u2, v2);
            t.vertexUV(x2, y1, z1, u2, v0);

            t.vertexUV(x2, y1, z1, u0, v0);
            t.vertexUV(x2, y0, z1, u0, v2);
            t.vertexUV(x0, y0, z1, u2, v2);
            t.vertexUV(x0, y1, z1, u2, v0);
        }

        if (up) {
            // small edge texture
            t.vertexUV(x0, y1 + noZFightingOffset, iz1, iu1, iv2);
            t.vertexUV(x2, y1 + noZFightingOffset, iz1, iu1, iv0);
            t.vertexUV(x2, y1 + noZFightingOffset, iz0, iu0, iv0);
            t.vertexUV(x0, y1 + noZFightingOffset, iz0, iu0, iv2);

            t.vertexUV(x2, y1 + noZFightingOffset, iz1, iu1, iv2);
            t.vertexUV(x0, y1 + noZFightingOffset, iz1, iu1, iv0);
            t.vertexUV(x0, y1 + noZFightingOffset, iz0, iu0, iv0);
            t.vertexUV(x2, y1 + noZFightingOffset, iz0, iu0, iv2);
        } else {
            if (isOpen(-1, 1, 0)) {
                t.vertexUV(x0, y1 + noZFightingOffset, iz1, iu1, iv1);
                t.vertexUV(x1, y1 + noZFightingOffset, iz1, iu1, iv2);
                t.vertexUV(x1, y1 + noZFightingOffset, iz0, iu0, iv2);
                t.vertexUV(x0, y1 + noZFightingOffset, iz0, iu0, iv1);

                t.vertexUV(x1, y1 + noZFightingOffset, iz1, iu1, iv1);
                t.vertexUV(x0, y1 + noZFightingOffset, iz1, iu1, iv2);
                t.vertexUV(x0, y1 + noZFightingOffset, iz0, iu0, iv2);
                t.vertexUV(x1, y1 + noZFightingOffset, iz0, iu0, iv1);
            }
            if (isOpen(1, 1, 0)) {
                t.vertexUV(x1, y1 + noZFightingOffset, iz1, iu1, iv0);
                t.vertexUV(x2, y1 + noZFightingOffset, iz1, iu1, iv1);
                t.vertexUV(x2, y1 + noZFightingOffset, iz0, iu0, iv1);
                t.vertexUV(x1, y1 + noZFightingOffset, iz0, iu0, iv0);

                t.vertexUV(x2, y1 + noZFightingOffset, iz1, iu1, iv0);
                t.vertexUV(x1, y1 + noZFightingOffset, iz1, iu1, iv1);
                t.vertexUV(x1, y1 + noZFightingOffset, iz0, iu0, iv1);
                t.vertexUV(x2, y1 + noZFightingOffset, iz0, iu0, iv0);
            }
        }
        if (down) {
            // small edge texture
            t.vertexUV(x0, y0 - noZFightingOffset, iz1, iu1, iv2);
            t.vertexUV(x2, y0 - noZFightingOffset, iz1, iu1, iv0);
            t.vertexUV(x2, y0 - noZFightingOffset, iz0, iu0, iv0);
            t.vertexUV(x0, y0 - noZFightingOffset, iz0, iu0, iv2);

            t.vertexUV(x2, y0 - noZFightingOffset, iz1, iu1, iv2);
            t.vertexUV(x0, y0 - noZFightingOffset, iz1, iu1, iv0);
            t.vertexUV(x0, y0 - noZFightingOffset, iz0, iu0, iv0);
            t.vertexUV(x2, y0 - noZFightingOffset, iz0, iu0, iv2);
        } else {
            if (isOpen(-1, -1, 0)) {
                t.vertexUV(x0, y0 - noZFightingOffset, iz1, iu1, iv1);
                t.vertexUV(x1, y0 - noZFightingOffset, iz1, iu1, iv2);
                t.vertexUV(x1, y0 - noZFightingOffset, iz0, iu0, iv2);
                t.vertexUV(x0, y0 - noZFightingOffset, iz0, iu0, iv1);

                t.vertexUV(x1, y0 - noZFightingOffset, iz1, iu1, iv1);
                t.vertexUV(x0, y0 - noZFightingOffset, iz1, iu1, iv2);
                t.vertexUV(x0, y0 - noZFightingOffset, iz0, iu0, iv2);
                t.vertexUV(x1, y0 - noZFightingOffset, iz0, iu0, iv1);
            }
            if (isOpen(1, -1, 0)) {
                t.vertexUV(x1, y0 - noZFightingOffset, iz1, iu1, iv0);
                t.vertexUV(x2, y0 - noZFightingOffset, iz1, iu1, iv1);
                t.vertexUV(x2, y0 - noZFightingOffset, iz0, iu0, iv1);
                t.vertexUV(x1, y0 - noZFightingOffset, iz0, iu0, iv0);

                t.vertexUV(x2, y0 - noZFightingOffset, iz1, iu1, iv0);
                t.vertexUV(x1, y0 - noZFightingOffset, iz1, iu1, iv1);
                t.vertexUV(x1, y0 - noZFightingOffset, iz0, iu0, iv1);
                t.vertexUV(x2, y0 - noZFightingOffset, iz0, iu0, iv0);
            }
        }

    } else if (w && !e) {
        // half-step towards west
        if (!isGlass) {
            t.vertexUV(x0, y1, z1, u0, v0);
            t.vertexUV(x0, y0, z1, u0, v2);
            t.vertexUV(x1, y0, z1, u1, v2);
            t.vertexUV(x1, y1, z1, u1, v0);

            t.vertexUV(x1, y1, z1, u0, v0);
            t.vertexUV(x1, y0, z1, u0, v2);
            t.vertexUV(x0, y0, z1, u1, v2);
            t.vertexUV(x0, y1, z1, u1, v0);
        }

        // small edge texture
        if (!s && !n) {
            t.vertexUV(x1, y1, iz1, iu0, iv0);
            t.vertexUV(x1, y0, iz1, iu0, iv2);
            t.vertexUV(x1, y0, iz0, iu1, iv2);
            t.vertexUV(x1, y1, iz0, iu1, iv0);

            t.vertexUV(x1, y1, iz0, iu0, iv0);
            t.vertexUV(x1, y0, iz0, iu0, iv2);
            t.vertexUV(x1, y0, iz1, iu1, iv2);
            t.vertexUV(x1, y1, iz1, iu1, iv0);
        }

        if (up || isOpen(-1, 1, 0)) {
            // small edge texture
            t.vertexUV(x0, y1 + noZFightingOffset, iz1, iu1, iv1);
            t.vertexUV(x1, y1 + noZFightingOffset, iz1, iu1, iv2);
            t.vertexUV(x1, y1 + noZFightingOffset, iz0, iu0, iv2);
            t.vertexUV(x0, y1 + noZFightingOffset, iz0, iu0, iv1);

            t.vertexUV(x1, y1 + noZFightingOffset, iz1, iu1, iv1);
            t.vertexUV(x0, y1 + noZFightingOffset, iz1, iu1, iv2);
            t.vertexUV(x0, y1 + noZFightingOffset, iz0, iu0, iv2);
            t.vertexUV(x1, y1 + noZFightingOffset, iz0, iu0, iv1);
        }
        if (down || isOpen(-1, -1, 0)) {
            // small edge texture
            t.vertexUV(x0, y0 - noZFightingOffset, iz1, iu1, iv1);
            t.vertexUV(x1, y0 - noZFightingOffset, iz1, iu1, iv2);
            t.vertexUV(x1, y0 - noZFightingOffset, iz0, iu0, iv2);
            t.vertexUV(x0, y0 - noZFightingOffset, iz0, iu0, iv1);

            t.vertexUV(x1, y0 - noZFightingOffset, iz1, iu1, iv1);
            t.vertexUV(x0, y0 - noZFightingOffset, iz1, iu1, iv2);
            t.vertexUV(x0, y0 - noZFightingOffset, iz0, iu0, iv2);
            t.vertexUV(x1, y0 - noZFightingOffset, iz0, iu0, iv1);
        }

    } else if (!w && e) {
        // half-step towards east
        if (!isGlass) {
            t.vertexUV(x1, y1, z1, u1, v0);
            t.vertexUV(x1, y0, z1, u1, v2);
            t.vertexUV(x2, y0, z1, u2, v2);
            t.vertexUV(x2, y1, z1, u2, v0);

            t.vertexUV(x2, y1, z1, u1, v0);
            t.vertexUV(x2, y0, z1, u1, v2);
            t.vertexUV(x1, y0, z1, u2, v2);
            t.vertexUV(x1, y1, z1, u2, v0);
        }

        // small edge texture
        if (!s && !n) {
            t.vertexUV(x1, y1, iz0, iu0, iv0);
            t.vertexUV(x1, y0, iz0, iu0, iv2);
            t.vertexUV(x1, y0, iz1, iu1, iv2);
            t.vertexUV(x1, y1, iz1, iu1, iv0);

            t.vertexUV(x1, y1, iz1, iu0, iv0);
            t.vertexUV(x1, y0, iz1, iu0, iv2);
            t.vertexUV(x1, y0, iz0, iu1, iv2);
            t.vertexUV(x1, y1, iz0, iu1, iv0);
        }

        if (up || isOpen(1, 1, 0)) {
            // small edge texture
            t.vertexUV(x1, y1 + noZFightingOffset, iz1, iu1, iv0);
            t.vertexUV(x2, y1 + noZFightingOffset, iz1, iu1, iv1);
            t.vertexUV(x2, y1 + noZFightingOffset, iz0, iu0, iv1);
            t.vertexUV(x1, y1 + noZFightingOffset, iz0, iu0, iv0);

            t.vertexUV(x2, y1 + noZFightingOffset, iz1, iu1, iv0);
            t.vertexUV(x1, y1 + noZFightingOffset, iz1, iu1, iv1);
            t.vertexUV(x1, y1 + noZFightingOffset, iz0, iu0, iv1);
            t.vertexUV(x2, y1 + noZFightingOffset, iz0, iu0, iv0);
        }
        if (down || isOpen(1, -1, 0)) {
            // small edge texture
            t.vertexUV(x1, y0 - noZFightingOffset, iz1, iu1, iv0);
            t.vertexUV(x2, y0 - noZFightingOffset, iz1, iu1, iv1);
            t.vertexUV(x2, y0 - noZFightingOffset, iz0, iu0, iv1);
            t.vertexUV(x1, y0 - noZFightingOffset, iz0, iu0, iv0);

            t.vertexUV(x2, y0 - noZFightingOffset, iz1, iu1, iv0);
            t.vertexUV(x1, y0 - noZFightingOffset, iz1, iu1, iv1);
            t.vertexUV(x1, y0 - noZFightingOffset, iz0, iu0, iv1);
            t.vertexUV(x2, y0 - noZFightingOffset, iz0, iu0, iv0);
        }
    }

    if ((n && s) || (!w && !e && !n && !s)) {
        // straight north-south
        if (!isGlass) {
            t.vertexUV(x1, y1, z2, u0, v0);
            t.vertexUV(x1, y0, z2, u0, v2);
            t.vertexUV(x1, y0, z0, u2, v2);
            t.vertexUV(x1, y1, z0, u2, v0);

            t.vertexUV(x1, y1, z0, u0, v0);
            t.vertexUV(x1, y0, z0, u0, v2);
            t.vertexUV(x1, y0, z2, u2, v2);
            t.vertexUV(x1, y1, z2, u2, v0);
        }

        if (up) {
            // small edge texture
            t.vertexUV(ix1, y1, z2, iu1, iv2);
            t.vertexUV(ix1, y1, z0, iu1, iv0);
            t.vertexUV(ix0, y1, z0, iu0, iv0);
            t.vertexUV(ix0, y1, z2, iu0, iv2);

            t.vertexUV(ix1, y1, z0, iu1, iv2);
            t.vertexUV(ix1, y1, z2, iu1, iv0);
            t.vertexUV(ix0, y1, z2, iu0, iv0);
            t.vertexUV(ix0, y1, z0, iu0, iv2);
        } else {
            if (isOpen(0, 1, -1)) {
                t.vertexUV(ix0, y1, z0, iu1, iv0);
                t.vertexUV(ix0, y1, z1, iu1, iv1);
                t.vertexUV(ix1, y1, z1, iu0, iv1);
                t.vertexUV(ix1, y1, z0, iu0, iv0);

                t.vertexUV(ix0, y1, z1, iu1, iv0);
                t.vertexUV(ix0, y1, z0, iu1, iv1);
                t.vertexUV(ix1, y1, z0, iu0, iv1);
                t.vertexUV(ix1, y1, z1, iu0, iv0);
            }
            if (isOpen(0, 1, 1)) {
                t.vertexUV(ix0, y1, z1, iu0, iv1);
                t.vertexUV(ix0, y1, z2, iu0, iv2);
                t.vertexUV(ix1, y1, z2, iu1, iv2);
                t.vertexUV(ix1, y1, z1, iu1, iv1);

                t.vertexUV(ix0, y1, z2, iu0, iv1);
                t.vertexUV(ix0, y1, z1, iu0, iv2);
                t.vertexUV(ix1, y1, z1, iu1, iv2);
                t.vertexUV(ix1, y1, z2, iu1, iv1);
            }
        }
        if (down) {
            // small edge texture
            t.vertexUV(ix1, y0, z2, iu1, iv2);
            t.vertexUV(ix1, y0, z0, iu1, iv0);
            t.vertexUV(ix0, y0, z0, iu0, iv0);
            t.vertexUV(ix0, y0, z2, iu0, iv2);

            t.vertexUV(ix1, y0, z0, iu1, iv2);
            t.vertexUV(ix1, y0, z2, iu1, iv0);
            t.vertexUV(ix0, y0, z2, iu0, iv0);
            t.vertexUV(ix0, y0, z0, iu0, iv2);
        } else {
            if (isOpen(0, -1, -1)) {
                // north half-step
                t.vertexUV(ix0, y0, z0, iu1, iv0);
                t.vertexUV(ix0, y0, z1, iu1, iv1);
                t.vertexUV(ix1, y0, z1, iu0, iv1);
                t.vertexUV(ix1, y0, z0, iu0, iv0);

                t.vertexUV(ix0, y0, z1, iu1, iv0);
                t.vertexUV(ix0, y0, z0, iu1, iv1);
                t.vertexUV(ix1, y0, z0, iu0, iv1);
                t.vertexUV(ix1, y0, z1, iu0, iv0);
            }
            if (isOpen(0, -1, 1)) {
                // south half-step
                t.vertexUV(ix0, y0, z1, iu0, iv1);
                t.vertexUV(ix0, y0, z2, iu0, iv2);
                t.vertexUV(ix1, y0, z2, iu1, iv2);
                t.vertexUV(ix1, y0, z1, iu1, iv1);

                t.vertexUV(ix0, y0, z2, iu0, iv1);
                t.vertexUV(ix0, y0, z1, iu0, iv2);
                t.vertexUV(ix1, y0, z1, iu1, iv2);
                t.vertexUV(ix1, y0, z2, iu1, iv1);
            }
        }

    } else if (n && !s) {
        // half-step towards north
        if (!isGlass) {
            t.vertexUV(x1, y1, z0, u0, v0);
            t.vertexUV(x1, y0, z0, u0, v2);
            t.vertexUV(x1, y0, z1, u1, v2);
            t.vertexUV(x1, y1, z1, u1, v0);

            t.vertexUV(x1, y1, z1, u0, v0);
            t.vertexUV(x1, y0, z1, u0, v2);
            t.vertexUV(x1, y0, z0, u1, v2);
            t.vertexUV(x1, y1, z0, u1, v0);
        }

        // small edge texture
        if (!e && !w) {
            t.vertexUV(ix0, y1, z1, iu0, iv0);
            t.vertexUV(ix0, y0, z1, iu0, iv2);
            t.vertexUV(ix1, y0, z1, iu1, iv2);
            t.vertexUV(ix1, y1, z1, iu1, iv0);

            t.vertexUV(ix1, y1, z1, iu0, iv0);
            t.vertexUV(ix1, y0, z1, iu0, iv2);
            t.vertexUV(ix0, y0, z1, iu1, iv2);
            t.vertexUV(ix0, y1, z1, iu1, iv0);
        }

        if (up || isOpen(0, 1, -1)) {
            // small edge texture
            t.vertexUV(ix0, y1, z0, iu1, iv0);
            t.vertexUV(ix0, y1, z1, iu1, iv1);
            t.vertexUV(ix1, y1, z1, iu0, iv1);
            t.vertexUV(ix1, y1, z0, iu0, iv0);

            t.vertexUV(ix0, y1, z1, iu1, iv0);
            t.vertexUV(ix0, y1, z0, iu1, iv1);
            t.vertexUV(ix1, y1, z0, iu0, iv1);
            t.vertexUV(ix1, y1, z1, iu0, iv0);
        }

        if (down || isOpen(0, -1, -1)) {
            // small edge texture
            t.vertexUV(ix0, y0, z0, iu1, iv0);
            t.vertexUV(ix0, y0, z1, iu1, iv1);
            t.vertexUV(ix1, y0, z1, iu0, iv1);
            t.vertexUV(ix1, y0, z0, iu0, iv0);

            t.vertexUV(ix0, y0, z1, iu1, iv0);
            t.vertexUV(ix0, y0, z0, iu1, iv1);
            t.vertexUV(ix1, y0, z0, iu0, iv1);
            t.vertexUV(ix1, y0, z1, iu0, iv0);
        }

    } else if (!n && s) {
        // half-step towards south
        if (!isGlass) {
            t.vertexUV(x1, y1, z1, u1, v0);
            t.vertexUV(x1, y0, z1, u1, v2);
            t.vertexUV(x1, y0, z2, u2, v2);
            t.vertexUV(x1, y1, z2, u2, v0);

            t.vertexUV(x1, y1, z2, u1, v0);
            t.vertexUV(x1, y0, z2, u1, v2);
            t.vertexUV(x1, y0, z1, u2, v2);
            t.vertexUV(x1, y1, z1, u2, v0);
        }

        // small edge texture
        if (!e && !w) {
            t.vertexUV(ix1, y1, z1, iu0, iv0);
            t.vertexUV(ix1, y0, z1, iu0, iv2);
            t.vertexUV(ix0, y0, z1, iu1, iv2);
            t.vertexUV(ix0, y1, z1, iu1, iv0);

            t.vertexUV(ix0, y1, z1, iu0, iv0);
            t.vertexUV(ix0, y0, z1, iu0, iv2);
            t.vertexUV(ix1, y0, z1, iu1, iv2);
            t.vertexUV(ix1, y1, z1, iu1, iv0);
        }

        if (up || isOpen(0, 1, 1)) {
            // small edge texture
            t.vertexUV(ix0, y1, z1, iu0, iv1);
            t.vertexUV(ix0, y1, z2, iu0, iv2);
            t.vertexUV(ix1, y1, z2, iu1, iv2);
            t.vertexUV(ix1, y1, z1, iu1, iv1);

            t.vertexUV(ix0, y1, z2, iu0, iv1);
            t.vertexUV(ix0, y1, z1, iu0, iv2);
            t.vertexUV(ix1, y1, z1, iu1, iv2);
            t.vertexUV(ix1, y1, z2, iu1, iv1);
        }
        if (down || isOpen(0, -1, 1)) {
            // small edge texture
            t.vertexUV(ix0, y0, z1, iu0, iv1);
            t.vertexUV(ix0, y0, z2, iu0, iv2);
            t.vertexUV(ix1, y0, z2, iu1, iv2);
            t.vertexUV(ix1, y0, z1, iu1, iv1);

            t.vertexUV(ix0, y0, z2, iu0, iv1);
            t.vertexUV(ix0, y0, z1, iu0, iv2);
            t.vertexUV(ix1, y0, z1, iu1, iv2);
            t.vertexUV(ix1, y0, z2, iu1, iv1);
        }
    }

    return true;
}

void TileRenderer::tesselateRowTexture(Tile* tt, int data, float x, float y, float z) {
    Tesselator& t = Tesselator::instance;

    int tex = tt->getTexture(0, data);
    if (fixedTexture >= 0) tex = fixedTexture;

    int xt = (tex & 0xf) << 4;
    int yt = tex & 0xf0;
    float u0 = (xt) / 256.0f;
    float u1 = (xt + 15.99f) / 256.f;
    float v0 = (yt) / 256.0f;
    float v1 = (yt + 15.99f) / 256.0f;

    float x0 = x + 0.5f - 0.25f;
    float x1 = x + 0.5f + 0.25f;
    float z0 = z + 0.5f - 0.5f;
    float z1 = z + 0.5f + 0.5f;
    t.vertexUV(x0, y + 1, z0, u0, v0);
    t.vertexUV(x0, y + 0, z0, u0, v1);
    t.vertexUV(x0, y + 0, z1, u1, v1);
    t.vertexUV(x0, y + 1, z1, u1, v0);

    t.vertexUV(x0, y + 1, z1, u0, v0);
    t.vertexUV(x0, y + 0, z1, u0, v1);
    t.vertexUV(x0, y + 0, z0, u1, v1);
    t.vertexUV(x0, y + 1, z0, u1, v0);

    t.vertexUV(x1, y + 1, z1, u0, v0);
    t.vertexUV(x1, y + 0, z1, u0, v1);
    t.vertexUV(x1, y + 0, z0, u1, v1);
    t.vertexUV(x1, y + 1, z0, u1, v0);

    t.vertexUV(x1, y + 1, z0, u0, v0);
    t.vertexUV(x1, y + 0, z0, u0, v1);
    t.vertexUV(x1, y + 0, z1, u1, v1);
    t.vertexUV(x1, y + 1, z1, u1, v0);

    x0 = x + 0.5f - 0.5f;
    x1 = x + 0.5f + 0.5f;
    z0 = z + 0.5f - 0.25f;
    z1 = z + 0.5f + 0.25f;

    t.vertexUV(x0, y + 1, z0, u0, v0);
    t.vertexUV(x0, y + 0, z0, u0, v1);
    t.vertexUV(x1, y + 0, z0, u1, v1);
    t.vertexUV(x1, y + 1, z0, u1, v0);

    t.vertexUV(x1, y + 1, z0, u0, v0);
    t.vertexUV(x1, y + 0, z0, u0, v1);
    t.vertexUV(x0, y + 0, z0, u1, v1);
    t.vertexUV(x0, y + 1, z0, u1, v0);

    t.vertexUV(x1, y + 1, z1, u0, v0);
    t.vertexUV(x1, y + 0, z1, u0, v1);
    t.vertexUV(x0, y + 0, z1, u1, v1);
    t.vertexUV(x0, y + 1, z1, u1, v0);

    t.vertexUV(x0, y + 1, z1, u0, v0);
    t.vertexUV(x0, y + 0, z1, u0, v1);
    t.vertexUV(x1, y + 0, z1, u1, v1);
    t.vertexUV(x1, y + 1, z1, u1, v0);
}
