#pragma once

#include <array>

#include "../../world/level/CellLight.h"
#include "../../world/phys/Vec3.h"

class ItemInstance;
class Level;
class Player;

// The light of torches and other shining blocks in the hands of players. It is only drawn: nothing in the level
// knows of it, and it goes through walls.
class HeldLight
{
public:
    // Its light gets weaker by a level a block
    struct Lamp {
        float x = 0, y = 0, z = 0;
        float light = 0; // of the lamp itself, 0 when there is none
    };
    static constexpr int MaxLamps = 8;
    using Lamps = std::array<Lamp, MaxLamps>;

    // For the frame: the lamps nearest to the camera, a is the share of the tick
    static void update(const Level& level, const Vec3& camera, float a);
    static void clear() { lamps = {}; }

    static bool isAnywhere() { return lamps[0].light > 0; }
    static const Lamps& getLamps() { return lamps; }

    // The light of a place with that of the lamps
    static CellLight add(const CellLight& light, const Vec3& place);

private:
    static Lamp getLamp(Player& player, float a);

    // Those that shine are the first
    static Lamps lamps;
};
