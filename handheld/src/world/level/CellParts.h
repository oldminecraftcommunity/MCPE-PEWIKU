#ifndef NET_MINECRAFT_WORLD_LEVEL__CellParts_H__
#define NET_MINECRAFT_WORLD_LEVEL__CellParts_H__

// The eight equal parts of a cell, a bit for each: x + 2 * y + 4 * z, where 1 is the upper half along the axis
class CellParts
{
public:
    static constexpr int LOWER_HALF = 0x33;
    static constexpr int UPPER_HALF = 0xcc;

    // The half of the cell at that side
    static constexpr int getHalf(int face) {
        constexpr int Halves[6] = {LOWER_HALF, UPPER_HALF, 0x0f, 0xf0, 0x55, 0xaa};
        return Halves[face];
    }

    // Whether the parts of two neighbours cover the whole side between them, each alone or both together.
    // The face is that of the first cell.
    static constexpr bool coverSide(int parts, int nextParts, int face) {
        constexpr int BitSteps[3] = {2, 4, 1};
        const int step = BitSteps[face / 2], half = getHalf(face);
        const int touching = (face & 1) != 0 ? nextParts << step : nextParts >> step;
        return ((parts | touching) & half) == half;
    }
};

#endif /*NET_MINECRAFT_WORLD_LEVEL__CellParts_H__*/
