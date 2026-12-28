#pragma once

#include <array>
#include <cstdint>

#include "../Facing.h"

// The light that a lamp gives to a cell: as far as it reaches, less the distance
struct LampRay {
    static constexpr int UnitsPerLevel = 64;

    // From the lamp to the cell
    std::int8_t x = 0, y = 0, z = 0;
    // The light of the lamp less what the way took. 0: the cell is dark
    std::uint8_t reach = 0;

    static LampRay fromLamp(int light) { return {0, 0, 0, static_cast<std::uint8_t>(light)}; }

    bool isDark() const { return reach == 0; }
    int getUnits() const { return reach * UnitsPerLevel - Distances[x * x + y * y + z * z]; }
    float getLight() const { return getUnits() / static_cast<float>(UnitsPerLevel); }
    // For the rules of the game: it is as light as it looks or lighter
    int getWholeLight() const { return (getUnits() + UnitsPerLevel - 1) / UnitsPerLevel; }

    // Never false both ways for two different rays, so that a cell always takes the same one
    bool isBrighterThan(const LampRay& other) const {
        const int light = getUnits(), otherLight = other.getUnits();
        return light != otherLight ? light > otherLight : getKey() > other.getKey();
    }

    // What is left for the neighbour at that side, which takes away as much. A step back to the lamp goes around
    // something, so it costs the way there and back.
    LampRay pass(int face, int taken) const {
        const int stepX = Facing::STEP_X[face], stepY = Facing::STEP_Y[face], stepZ = Facing::STEP_Z[face];
        const bool isBack = x * stepX + y * stepY + z * stepZ < 0;
        const int left = reach - (taken - 1) - (isBack ? 2 : 0);
        const int nextX = x + stepX, nextY = y + stepY, nextZ = z + stepZ;
        if (left <= 0 || left * UnitsPerLevel <= Distances[nextX * nextX + nextY * nextY + nextZ * nextZ]) return {};
        return {
            static_cast<std::int8_t>(nextX), static_cast<std::int8_t>(nextY), static_cast<std::int8_t>(nextZ),
            static_cast<std::uint8_t>(left)
        };
    }

    bool operator==(const LampRay& other) const = default;

private:
    std::uint32_t getKey() const {
        return static_cast<std::uint32_t>(reach) << 24 | static_cast<std::uint32_t>(x & 0xff) << 16 |
               static_cast<std::uint32_t>(y & 0xff) << 8 | static_cast<std::uint32_t>(z & 0xff);
    }

    // The length of a way by its square, in units. No ray goes farther than 15, and one step more is asked for.
    static constexpr std::array<std::uint16_t, 256> Distances = [] {
        std::array<std::uint16_t, 256> distances{};
        int distance = 0;
        for (int square = 0; square < 256; ++square) {
            while ((2 * distance + 1) * (2 * distance + 1) <= 4 * square * UnitsPerLevel * UnitsPerLevel)
                ++distance;
            distances[square] = static_cast<std::uint16_t>(distance);
        }
        return distances;
    }();
};
