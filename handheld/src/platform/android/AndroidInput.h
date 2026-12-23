#pragma once

#include "../input/Multitouch.h"

#include <array>

struct GameActivityMotionEvent;

// Turns the fingers and keys of Android into those of the game
class AndroidInput
{
public:
    AndroidInput();

    // The key of the game for a key of Android, 0 when there is none
    static int getKey(int androidKey);
    static void pressKey(int key);

    // Before the events of a frame
    void beginFrame();
    void feedMotion(const GameActivityMotionEvent& event, bool isInWorld);
    void releaseAll();

private:
    // Values of a slot without a finger; a finger of Android has an id from 0
    static constexpr int Free = -1;
    static constexpr int ReleaseLater = -2;

    void releaseFinger(int slot);
    static void feed(int slot, char button, char state, short x, short y);

    // The finger in each slot of Multitouch
    std::array<int, Multitouch::MAX_POINTERS> fingers;
};
