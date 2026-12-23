#ifndef NET_MINECRAFT__Direction_H__
#define NET_MINECRAFT__Direction_H__

//package net.minecraft;

#include "Facing.h"

class Direction
{
public:
    static constexpr int UNDEFINED = -1;
    static constexpr int SOUTH = 0;
    static constexpr int WEST = 1;
    static constexpr int NORTH = 2;
    static constexpr int EAST = 3;

    // for [direction] it gives [tile-face]
    static constexpr int DIRECTION_FACING[4] = {Facing::SOUTH, Facing::WEST, Facing::NORTH, Facing::EAST};

    // for a given face gives direction
    static constexpr int FACING_DIRECTION[6] = {UNDEFINED, UNDEFINED, NORTH, SOUTH, WEST, EAST};

    // for [direction] it gives [opposite direction]
    static constexpr int DIRECTION_OPPOSITE[4] = {NORTH, EAST, SOUTH, WEST};

    // for [direction][world-facing] it gives [tile-facing]
    static constexpr int RELATIVE_DIRECTION_FACING[4][6] = {
        // south
        {Facing::DOWN, Facing::UP, Facing::SOUTH, Facing::NORTH, Facing::EAST, Facing::WEST},
        // west
        {Facing::DOWN, Facing::UP, Facing::EAST, Facing::WEST, Facing::NORTH, Facing::SOUTH},
        // north
        {Facing::DOWN, Facing::UP, Facing::NORTH, Facing::SOUTH, Facing::WEST, Facing::EAST},
        // east
        {Facing::DOWN, Facing::UP, Facing::WEST, Facing::EAST, Facing::SOUTH, Facing::NORTH},
    };
};

#endif /*NET_MINECRAFT__Direction_H__*/
