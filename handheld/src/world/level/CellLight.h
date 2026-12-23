#ifndef NET_MINECRAFT_WORLD_LEVEL__CellLight_H__
#define NET_MINECRAFT_WORLD_LEVEL__CellLight_H__

#include <algorithm>

// What reaches a cell from the blocks and from the sky, from 0 to 15 each. The time of day is not in it.
struct CellLight {
    CellLight() : block(0), sky(0) {}
    CellLight(float block, float sky) : block(block), sky(sky) {}

    // Of each kind the brighter one
    static CellLight brighter(const CellLight& a, const CellLight& b) {
        return CellLight((std::max)(a.block, b.block), (std::max)(a.sky, b.sky));
    }

    CellLight operator+(const CellLight& other) const { return CellLight(block + other.block, sky + other.sky); }
    CellLight operator*(float factor) const { return CellLight(block * factor, sky * factor); }

    float block, sky;
};

#endif /*NET_MINECRAFT_WORLD_LEVEL__CellLight_H__*/
