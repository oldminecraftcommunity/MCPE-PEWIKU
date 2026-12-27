#pragma once

#include "../IntRectangle.h"

// A line of the steps of a task: each step has its own part, a fill grows in it
namespace ProgressBarLayout {

constexpr int Gap = 3; // between the parts
constexpr int SmallestRunner = 6;
constexpr double RunnerPeriod = 1.6; // seconds there and back

struct Span {
    int x, width;
};

// The steps share the width, the pixels that do not divide go to the first ones
inline IntRectangle step(const IntRectangle& bar, int count, int index) {
    const int free = bar.w - Gap * (count - 1);
    const int base = free / count, extra = free % count;
    const int x = bar.x + index * (base + Gap) + (index < extra ? index : extra);
    return {x, bar.y, base + (index < extra ? 1 : 0), bar.h};
}

// The width of a fill in a part of this width
inline int fill(int track, float fraction) {
    const float clamped = fraction < 0 ? 0 : fraction > 1 ? 1 : fraction;
    return int(track * clamped + 0.5f);
}

// Of a step whose progress is not known: a block that runs there and back, slower at the ends
inline Span runner(int track, double seconds) {
    int width = track / 3;
    if (width < SmallestRunner) width = track < SmallestRunner ? track : SmallestRunner;
    double phase = seconds / RunnerPeriod;
    phase -= (long long)phase;
    const double way = phase < 0.5 ? phase * 2 : 2 - phase * 2;
    const double eased = way * way * (3 - 2 * way);
    return {int((track - width) * eased + 0.5), width};
}

} // namespace ProgressBarLayout
