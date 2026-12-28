#pragma once

// A number from 0 to 1 that a place always has. number: for several of them
inline float getPlaceHash(int x, int y, int z, int number = 0) {
    unsigned int hash = x * 73856093u ^ y * 19349663u ^ z * 83492791u ^ number * 2654435761u;
    hash = (hash ^ 61) ^ (hash >> 16);
    hash *= 9;
    hash ^= hash >> 4;
    hash *= 0x27d4eb2d;
    hash ^= hash >> 15;
    return (hash & 0xffff) / 65535.0f;
}
