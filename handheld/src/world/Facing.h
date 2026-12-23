#ifndef NET_MINECRAFT__Facing_H__
#define NET_MINECRAFT__Facing_H__

//package net.minecraft;

class Facing
{
public:
    static constexpr int DOWN = 0;
    static constexpr int UP = 1;
    static constexpr int NORTH = 2;
    static constexpr int SOUTH = 3;
    static constexpr int WEST = 4;
    static constexpr int EAST = 5;

    static const char* toString(int face) {
        if (face == DOWN) return "Down";
        if (face == UP) return "Up";
        if (face == NORTH) return "North";
        if (face == SOUTH) return "South";
        if (face == WEST) return "West";
        if (face == EAST) return "East";
        return "Unknown facing";
    }

    static constexpr int OPPOSITE_FACING[6] = {UP, DOWN, SOUTH, NORTH, EAST, WEST};
    static constexpr int STEP_X[6] = {0, 0, 0, 0, -1, 1};
    static constexpr int STEP_Y[6] = {-1, 1, 0, 0, 0, 0};
    static constexpr int STEP_Z[6] = {0, 0, -1, 1, 0, 0};
};

#endif /*NET_MINECRAFT__Facing_H__*/
