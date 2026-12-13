#include "SideLight.h"

#include <algorithm>

#include "../../util/Mth.h"
#include "../../world/level/Level.h"
#include "../../world/level/tile/Tile.h"

const int SideLight::Axes[6][3] = {
	{ 1, 0, 2 }, { 1, 0, 2 }, { 2, 0, 1 }, { 2, 0, 1 }, { 0, 2, 1 }, { 0, 2, 1 }
};

namespace {

// Of a corner with blocks all around
const float FullShade = 0.8f;
// How far from the side blocks still shade it. Of every block a corner sees this much to each side.
const float Reach = 0.5f;

bool isCaster(Tile* tile) {
	return tile && tile->isSolidRender() && tile->getRenderShape() == Tile::SHAPE_BLOCK && Tile::lightEmission[tile->id] == 0;
}

float getOverlap(float from0, float to0, float from1, float to1) {
	return (std::max)(0.0f, (std::min)(to0, to1) - (std::max)(from0, from1));
}

// Exactly a at 0 and b at 1
float lerp(float a, float b, float t) {
	return a * (1 - t) + b * t;
}

CellLight lerp(const CellLight& a, const CellLight& b, float t) {
	return a * (1 - t) + b * t;
}

} // namespace

void SideLight::getCell(int layer, int i, int j, int* position) const {
	const int* axes = Axes[face];
	position[axes[0]] = cell[axes[0]] + (layer == 0 ? 0 : (face & 1) ? 1 : -1);
	position[axes[1]] = cell[axes[1]] + i - 1;
	position[axes[2]] = cell[axes[2]] + j - 1;
}

SideLight::SideLight()
:	face(0),
	cell()
{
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
	calculateShade(cells, depth);
}

// The mean of the open cells around a corner, in the two layers by the depth of the side
void SideLight::calculateLight(LevelSource* level, Tile* tile, const int cells[Layers][3][3], float depth) {
	for (int layer = depth < 1 ? 0 : 1; layer < Layers; ++layer) {
		bool isOpen[3][3];
		CellLight light[3][3];
		for (int i = 0; i < 3; ++i)
			for (int j = 0; j < 3; ++j) {
				Tile* other = Tile::tiles[cells[layer][i][j]];
				isOpen[i][j] = !other || !other->isSolidRender() || Tile::lightEmission[other->id] > 0;
			}
		if (layer == 0) isOpen[1][1] = true;

		// Behind a block in front of the side is another room
		if (!isOpen[1][1] && depth < 1) return;

		for (int i = 0; i < 3; ++i)
			for (int j = 0; j < 3; ++j) {
				if (i != 1 && j != 1 && !isOpen[i][1] && !isOpen[1][j]) isOpen[i][j] = false;
				if (!isOpen[i][j]) continue;
				int position[3];
				getCell(layer, i, j, position);
				light[i][j] = tile->getLight(level, position[0], position[1], position[2]);
			}

		for (int i = 0; i < 2; ++i) {
			for (int j = 0; j < 2; ++j) {
				CellLight sum;
				int count = 0;
				for (int k = 0; k < 4; ++k) {
					const int ci = i + (k & 1), cj = j + (k >> 1);
					if (!isOpen[ci][cj]) continue;
					sum = sum + light[ci][cj];
					++count;
				}
				const CellLight mean = count == 0 ? CellLight() : sum * (1.0f / count);
				corners[i][j].light = layer == 0 || depth >= 1 ? mean : lerp(corners[i][j].light, mean, depth);
			}
		}
	}
}

// A corner takes shade from the blocks that fill the space around it in front of the side
void SideLight::calculateShade(const int cells[Layers][3][3], float depth) {
	const bool isPositive = (face & 1) != 0;

	// The space as halves of cells: the outer ones belong to the cells next to this one
	const int Halves = 4;
	static const int cellOfHalf[Halves] = { 0, 1, 1, 2 };
	float filled[Halves][Halves] = {};
	bool isEmpty = true;

	for (int layer = depth < 1 ? 0 : 1; layer < Layers; ++layer) {
		// Across the side, in the cells of the layer
		const float front = layer == 0 ? depth : depth - 1;
		const float from = isPositive ? front : 1 - front - Reach;
		const float share = getOverlap(from, from + Reach, 0, 1) / Reach;
		if (share <= 0) continue;

		for (int i = 0; i < 3; ++i) {
			for (int j = 0; j < 3; ++j) {
				if (!isCaster(Tile::tiles[cells[layer][i][j]])) continue;
				// A side that nothing covers has no block of another kind in its own cell
				if (layer == 0 && i == 1 && j == 1) continue;
				isEmpty = false;

				for (int hi = 0; hi < Halves; ++hi)
					for (int hj = 0; hj < Halves; ++hj)
						if (cellOfHalf[hi] == i && cellOfHalf[hj] == j) filled[hi][hj] += share;
			}
		}
	}

	for (int i = 0; i < 2; ++i) {
		for (int j = 0; j < 2; ++j) {
			corners[i][j].shade = 1;
			if (isEmpty) continue;

			// In order around the corner
			float around[4];
			float sum = 0;
			for (int k = 0; k < 4; ++k) {
				const int hi = i * 2 + (k == 1 || k == 2), hj = j * 2 + (k >= 2);
				around[k] = (std::min)(filled[hi][hj], 1.0f);
				sum += around[k];
			}
			// Two blocks that meet in the corner hide what is behind it
			sum = (std::max)(sum, 3 * (std::min)(around[0], around[2]));
			sum = (std::max)(sum, 3 * (std::min)(around[1], around[3]));
			corners[i][j].shade = 1 - FullShade * (std::min)(sum, 4.0f) / 4;
		}
	}
}

SideLight::Point SideLight::at(float x, float y, float z) const {
	const float position[3] = { x - cell[0], y - cell[1], z - cell[2] };
	const float i = Mth::clamp(position[Axes[face][1]], 0.0f, 1.0f);
	const float j = Mth::clamp(position[Axes[face][2]], 0.0f, 1.0f);

	Point point;
	point.shade = lerp(lerp(corners[0][0].shade, corners[0][1].shade, j), lerp(corners[1][0].shade, corners[1][1].shade, j), i);
	point.light = lerp(lerp(corners[0][0].light, corners[0][1].light, j), lerp(corners[1][0].light, corners[1][1].light, j), i);
	return point;
}
