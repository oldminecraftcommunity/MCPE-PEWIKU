#pragma once

#include <climits>
#include <vector>

// Keeps what was calculated for the corners of blocks: all the sides around a corner ask for the same
template <typename T> class CornerCache
{
public:
    CornerCache() : entries(1 << 3 * Bits) {}

    template <typename Calculate> const T& get(int x, int y, int z, Calculate&& calculate) {
        Entry& entry = entries[(x & Mask) | (z & Mask) << Bits | (y & Mask) << 2 * Bits];
        if (entry.x != x || entry.y != y || entry.z != z) entry = {x, y, z, calculate()};
        return entry.value;
    }

private:
    // Those of a chunk have places of their own
    static constexpr int Bits = 4, Mask = (1 << Bits) - 1;

    struct Entry {
        int x = INT_MIN, y = INT_MIN, z = INT_MIN;
        T value{};
    };
    std::vector<Entry> entries;
};
