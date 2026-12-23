#pragma once

// The chunks around the player that a guest waits for before it goes into the world; the rest come in the world
namespace NearChunks {

// The player's own chunk and one on each side: 3×3
const int Radius = 1;

struct Count {
    int received = 0;
    int total = 0;
};

// The chunks of a width×width world around (centerX, centerZ), and how many of them have come.
// `received` is indexed x * width + z
inline Count count(const bool* received, int width, int centerX, int centerZ, int radius = Radius) {
    Count result;
    for (int x = centerX - radius; x <= centerX + radius; ++x) {
        for (int z = centerZ - radius; z <= centerZ + radius; ++z) {
            if (x < 0 || x >= width || z < 0 || z >= width) continue;
            result.total++;
            if (received[x * width + z]) result.received++;
        }
    }
    return result;
}

} // namespace NearChunks
