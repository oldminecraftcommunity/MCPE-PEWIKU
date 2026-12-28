#include "ChestRenderer.h"

#include <algorithm>
#include <array>

#include "../gles.h"
#include "../EntityShading.h"
#include "../HeldLight.h"
#include "../SideLight.h"
#include "../Tesselator.h"
#include "../TileRenderer.h"
#include "../surface/SidePainter.h"
#include "../surface/SideVertex.h"
#include "../../Minecraft.h"
#include "../../../util/Mth.h"
#include "../../../world/Facing.h"
#include "../../../world/level/Level.h"
#include "../../../world/level/tile/Tile.h"
#include "../../../world/level/tile/entity/ChestTileEntity.h"

static float getRotation(int facing) {
    switch (facing) {
    case Facing::NORTH: return 180;
    case Facing::WEST: return 90;
    case Facing::EAST: return -90;
    default: return 0;
    }
}

// The large model goes to the right of the block when seen from the front
static float getPairOffset(const ChestTileEntity* chest, int facing) {
    const ChestTileEntity* pair = chest->getPair();
    if (!pair) return 0;
    const bool isPairFurther = pair->x > chest->x || pair->z > chest->z;
    const bool isTurned = facing == Facing::NORTH || facing == Facing::EAST;
    return isPairFurther == isTurned ? -1.0f : 0.0f;
}

void ChestRenderer::render(TileEntity* entity, float x, float y, float z, float a) {
    const ChestTileEntity* chest = static_cast<ChestTileEntity*>(entity);
    if (!chest->isMain()) return;

    const int facing = chest->level ? chest->getData() : Facing::SOUTH;
    const float closed = 1 - chest->getOpenness(a);
    const float openness = 1 - closed * closed * closed;
    const float lidRot = -openness * Mth::PI / 2;

    bindTexture(chest->getPair() ? "item/chest/double_normal.png" : Texture);
    if (chest->level && Minecraft::useAmbientOcclusion) {
        renderSmooth(chest, x, y, z, lidRot, openness);
        return;
    }

    glPushMatrix2();
    glTranslatef2(x, y + 1, z + 1);
    glScalef2(1, -1, -1);

    glTranslatef2(0.5f, 0.5f, 0.5f);
    glRotatef2(getRotation(facing), 0, 1, 0);
    glTranslatef2(-0.5f + getPairOffset(chest, facing), -0.5f, -0.5f);

    if (chest->getPair()) {
        largeChestModel.lid.xRot = lidRot;
        largeChestModel.render();
    } else {
        chestModel.lid.xRot = lidRot;
        chestModel.render();
    }
    glPopMatrix2();
}

namespace {

// From the axes of the model to those of the world, as render() has it
class Placement
{
public:
    Placement(int facing, float xOffset)
        : cos(Mth::cos(getRotation(facing) * Mth::DEGRAD)),
          sin(Mth::sin(getRotation(facing) * Mth::DEGRAD)),
          xOffset(xOffset) {}

    Vec3 turn(const Vec3& v) const { return Vec3(cos * v.x + sin * v.z, -v.y, sin * v.x - cos * v.z); }
    // In blocks from the corner of the chest's block
    Vec3 place(const Vec3& v) const {
        return turn(Vec3(v.x - 0.5f + xOffset, v.y - 0.5f, v.z - 0.5f)).add(0.5f, 0.5f, 0.5f);
    }

private:
    float cos, sin, xOffset;
};

int getFace(const Vec3& normal) {
    if (Mth::abs(normal.y) > 0.5f) return normal.y > 0 ? Facing::UP : Facing::DOWN;
    if (Mth::abs(normal.z) > 0.5f) return normal.z > 0 ? Facing::SOUTH : Facing::NORTH;
    return normal.x > 0 ? Facing::EAST : Facing::WEST;
}

} // namespace

void ChestRenderer::renderSmooth(
    const ChestTileEntity* chest, float x, float y, float z, float lidRot, float openness
) const {
    // In the order of Cube::Side
    static const Vec3 Normals[] = {
        Vec3(1, 0, 0), Vec3(-1, 0, 0), Vec3(0, -1, 0), Vec3(0, 1, 0), Vec3(0, 0, -1), Vec3(0, 0, 1),
    };
    const float Scale = 1 / 16.0f;

    const ChestTileEntity* pair = chest->getPair();
    const int facing = chest->getData();
    const Placement placement(facing, getPairOffset(chest, facing));
    const float lidCos = Mth::cos(lidRot), lidSin = Mth::sin(lidRot);

    SideLight sideLights[2][6];
    for (int i = 0; i < (pair ? 2 : 1); ++i) {
        const ChestTileEntity* half = i == 0 ? chest : pair;
        for (int face = 0; face < 6; ++face) {
            if (face == Facing::DOWN && chest->level->isSolidRenderTile(half->x, half->y - 1, half->z)) continue;
            const float depth = face == Facing::DOWN ? 1 : face == Facing::UP ? 14 * Scale : 15 * Scale;
            sideLights[i][face].calculate(chest->level, Tile::chest, half->x, half->y, half->z, face, depth);
        }
    }
    const SideLight::Point open = {1, chest->level->getLight(chest->x, chest->y, chest->z)};

    const ModelPart& bottom = pair ? largeChestModel.bottom : chestModel.bottom;
    const ModelPart& lid = pair ? largeChestModel.lid : chestModel.lid;
    const ModelPart& lock = pair ? largeChestModel.lock : chestModel.lock;

    Tesselator& t = Tesselator::instance;
    glShadeModel2(GL_SMOOTH);
    t.begin();
    for (const ModelPart* part : {&bottom, &lid, &lock}) {
        const bool isMoving = part != &bottom;
        for (int side = Cube::RIGHT; side <= Cube::BACK; ++side) {
            const bool isInside = side == (part == &bottom ? Cube::UP : Cube::DOWN) && part != &lock;
            const VertexPT* vertices = part->cubes[0]->getSide((Cube::Side)side).vertices;

            const Vec3& n = Normals[side];
            const Vec3 normal =
                placement.turn(isMoving ? Vec3(n.x, lidCos * n.y - lidSin * n.z, lidSin * n.y + lidCos * n.z) : n);
            const float light = EntityShading::getLight(normal);
            // All of the lock is as light as the side it is on
            const int face = getFace(placement.turn(Normals[part == &lock ? Cube::FRONT : side]));

            // A long side takes its light from two blocks
            const int pieces = pair && side != Cube::RIGHT && side != Cube::LEFT ? 2 : 1;
            for (int piece = 0; piece < pieces; ++piece) {
                const float from = piece / (float)pieces, to = (piece + 1) / (float)pieces;
                SideVertex corners[4];
                Vec3 closed[4];
                Vec3 middle;
                for (int i = 0; i < 4; ++i) {
                    // The first two vertices go along the side, and the last two back
                    const bool isFirst = i == 0 || i == 3;
                    const VertexPT& a = vertices[i < 2 ? 0 : 3];
                    const VertexPT& b = vertices[i < 2 ? 1 : 2];
                    const float along = isFirst ? from : to;
                    const Vec3 v(
                        Mth::lerp(a.pos.x, b.pos.x, along), Mth::lerp(a.pos.y, b.pos.y, along),
                        Mth::lerp(a.pos.z, b.pos.z, along)
                    );
                    const Vec3 turned =
                        isMoving ? Vec3(v.x, lidCos * v.y - lidSin * v.z, lidSin * v.y + lidCos * v.z) : v;
                    const Vec3 pivot(part->x, part->y, part->z);

                    closed[i] = placement.place((pivot + v) * Scale);
                    middle = middle + closed[i] * 0.25f;
                    const Vec3 position = placement.place((pivot + turned) * Scale);
                    corners[i] = {
                        x + position.x, y + position.y, z + position.z, Mth::lerp(a.u, b.u, along),
                        Mth::lerp(a.v, b.v, along)
                    };
                    corners[i].sky = SidePainter::getSkyPart(face);
                }

                const bool isOfPair = pair && (Mth::floor(middle.x) != 0 || Mth::floor(middle.z) != 0);
                const SideLight& sideLight = sideLights[isOfPair ? 1 : 0][face];
                const float share = isInside ? 1 : isMoving ? openness : 0;
                for (int i = 0; i < 4; ++i) {
                    const Vec3 place(chest->x + closed[i].x, chest->y + closed[i].y, chest->z + closed[i].z);
                    const SideLight::Point point = sideLight.at(place.x, place.y, place.z);
                    const float color = light * Mth::lerp(point.shade, open.shade, share);
                    std::fill_n(corners[i].color, 3, color);
                    corners[i].color[3] = 1;
                    corners[i].light = HeldLight::add(point.light * (1 - share) + open.light * share, place);
                }
                std::array<SideVertex, 8> halves;
                for (const SideVertex& vertex : SideVertex::split(corners, halves))
                    vertex.put();
            }
        }
    }
    t.draw();
    glShadeModel2(GL_FLAT);
}

void ChestRenderer::addIcon(float light, float alpha) const {
    const struct {
        Cube::Side side;
        float shade;
    } sides[] = {{Cube::UP, 1}, {Cube::FRONT, TileRenderer::GuiSouthShade}, {Cube::LEFT, TileRenderer::GuiWestShade}};

    Tesselator& t = Tesselator::instance;
    // From the far part to the near one: there is no depth test
    for (const ModelPart* part : {&chestModel.bottom, &chestModel.lid, &chestModel.lock}) {
        for (const auto& seen : sides) {
            t.shadedColor(0xffffff, light * seen.shade, alpha);
            part->addIconSide(t, seen.side, 1 / 16.0f);
        }
    }
}
