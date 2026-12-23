#pragma once

#include <cstddef>
#include <deque>

// Where an entity moved by another instance has been, as the moves came over the network. The entity is shown a
// little in the past, between the two moves around that time, so moves that come unevenly or a few ticks apart
// still look smooth.
class MovementBuffer
{
public:
    struct State {
        float x = 0, y = 0, z = 0;
        float yRot = 0, xRot = 0;
    };

    // A longer gap between two moves means the entity stood still in between
    static constexpr double MaxGap = 0.3;
    // A move this far in blocks is a jump to another place, not a step
    static constexpr float MaxStep = 8;
    static constexpr double MinDelay = 0.05, MaxDelay = 0.3, DelayMargin = 0.03;

    // Adds the move that came at `time` seconds. False when it is a jump: then only it is kept.
    bool add(double time, const State& state);
    // The state shown at `time`. False when no move came, or the last one was reached more than MaxGap ago and
    // the entity is left to itself.
    bool get(double time, State& state) const;
    // How far in the past the entity is shown: a bit more than the longest of the last gaps between moves
    double getDelay() const { return delay; }
    void clear();

private:
    struct Move {
        double time;
        State state;
    };
    static constexpr int GapCount = 4;
    static constexpr size_t MaxMoves = 32;

    void addGap(double gap);

    std::deque<Move> moves;
    double gaps[GapCount] = {};
    int gapCount = 0, nextGap = 0;
    double delay = 0.1;
};
