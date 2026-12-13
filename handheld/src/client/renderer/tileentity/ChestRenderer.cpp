#include "ChestRenderer.h"
#include "../gles.h"
#include "../Tesselator.h"
#include "../TileRenderer.h"
#include "../../../util/Mth.h"
#include "../../../world/Facing.h"
#include "../../../world/level/tile/entity/ChestTileEntity.h"

const char* const ChestRenderer::Texture = "item/chest/normal.png";

static float getRotation( int facing )
{
	switch (facing) {
	case Facing::NORTH: return 180;
	case Facing::WEST:  return 90;
	case Facing::EAST:  return -90;
	default:            return 0;
	}
}

void ChestRenderer::render( TileEntity* entity, float x, float y, float z, float a )
{
	const ChestTileEntity* chest = static_cast<ChestTileEntity*>(entity);
	if (!chest->isMain()) return;

	const int facing = chest->level ? chest->getData() : Facing::SOUTH;

	glPushMatrix2();
	glTranslatef2(x, y + 1, z + 1);
	glScalef2(1, -1, -1);

	glTranslatef2(0.5f, 0.5f, 0.5f);
	glRotatef2(getRotation(facing), 0, 1, 0);
	glTranslatef2(-0.5f, -0.5f, -0.5f);

	const float closed = 1 - chest->getOpenness(a);
	const float lidRot = -(1 - closed * closed * closed) * Mth::PI / 2;

	if (const ChestTileEntity* pair = chest->getPair()) {
		// The large model goes to the right of the block when seen from the front
		const bool isPairFurther = pair->x > chest->x || pair->z > chest->z;
		const bool isTurned = facing == Facing::NORTH || facing == Facing::EAST;
		if (isPairFurther == isTurned) glTranslatef2(-1, 0, 0);

		bindTexture("item/chest/double_normal.png");
		largeChestModel.lid.xRot = lidRot;
		largeChestModel.render();
	} else {
		bindTexture(Texture);
		chestModel.lid.xRot = lidRot;
		chestModel.render();
	}
	glPopMatrix2();
}

void ChestRenderer::addIcon( float light, float alpha ) const
{
	const struct { Cube::Side side; float shade; } sides[] = {
		{ Cube::UP, 1 }, { Cube::FRONT, TileRenderer::GuiSouthShade }, { Cube::LEFT, TileRenderer::GuiWestShade }
	};

	Tesselator& t = Tesselator::instance;
	// From the far part to the near one: there is no depth test
	for (const ModelPart* part : { &chestModel.bottom, &chestModel.lid, &chestModel.lock }) {
		for (const auto& seen : sides) {
			t.shadedColor(0xffffff, light * seen.shade, alpha);
			part->addIconSide(t, seen.side, 1 / 16.0f);
		}
	}
}
