#pragma once

#include "../IntRectangle.h"

// A bar of the steps of a task: each step has its own track, a fill grows in it
namespace ProgressBarLayout {

constexpr int Gap = 2;               // between the tracks
constexpr int Border = 2;            // of a track and of a fill
constexpr double RunnerPeriod = 1.6; // seconds there and back

struct Span {
    int x, width;
};

// The steps share the width, the pixels that do not divide go to the first ones
inline IntRectangle step(const IntRectangle& bar, int count, int index, int gap = Gap) {
    const int free = bar.w - gap * (count - 1);
    const int base = free / count, extra = free % count;
    const int x = bar.x + index * (base + gap) + (index < extra ? index : extra);
    return {x, bar.y, base + (index < extra ? 1 : 0), bar.h};
}

// Of a fill inside a track of this width; nothing until the fill can show its border
inline int fill(int track, float fraction) {
    const float clamped = fraction < 0 ? 0 : fraction > 1 ? 1 : fraction;
    const int width = int(track * clamped);
    return width < 2 * Border ? 0 : width;
}

// Of a step whose progress is not known: a block that runs there and back, slower at the ends
inline Span runner(int track, double seconds) {
    const int smallest = 2 * Border + 2;
    int width = track / 3;
    if (width < smallest) width = track < smallest ? track : smallest;
    double phase = seconds / RunnerPeriod;
    phase -= (long long)phase;
    const double way = phase < 0.5 ? phase * 2 : 2 - phase * 2;
    const double eased = way * way * (3 - 2 * way);
    return {int((track - width) * eased + 0.5), width};
}

} // namespace ProgressBarLayout
