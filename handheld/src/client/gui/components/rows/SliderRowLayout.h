#pragma once

#include "../../IntRectangle.h"

// A slider under its name. The thumb stays inside the track, so its left edge goes over a shorter way.
namespace SliderRowLayout {

constexpr int Height = 27;
constexpr int TextY = 3, MiddleY = 19;
constexpr int TrackHeight = 5, ThumbWidth = 7, ThumbHeight = 11, MarkWidth = 3, MarkHeight = 9;
constexpr int TouchTop = 12; // a press above it scrolls the list

inline float clamp(float share) {
    return share < 0 ? 0 : share > 1 ? 1 : share;
}

// From the left end of the track
inline int thumb(int trackWidth, float share) {
    return int((trackWidth - ThumbWidth) * clamp(share) + 0.5f);
}

// The share that puts the middle of the thumb under the pointer
inline float shareAt(int trackX, int trackWidth, int pointer) {
    return clamp((pointer - trackX - ThumbWidth / 2) / float(trackWidth - ThumbWidth));
}

inline int nearestStep(float share, int steps) {
    return int(clamp(share) * (steps - 1) + 0.5f);
}

inline float shareOf(int step, int steps) {
    return steps > 1 ? float(step) / (steps - 1) : 0;
}

// The marks stand under the middle of the thumb, the first and the last one at the ends of the track
inline int mark(int trackWidth, int step, int steps) {
    if (step == 0) return 0;
    if (step == steps - 1) return trackWidth - MarkWidth;
    return thumb(trackWidth, shareOf(step, steps)) + (ThumbWidth - MarkWidth) / 2;
}

// A mark next to the thumb is hidden: they would look like one crooked figure
inline bool showsMark(int markX, int thumbX) {
    const int distance = markX - thumbX - (ThumbWidth - MarkWidth) / 2;
    return distance > 6 || distance < -6;
}

} // namespace SliderRowLayout
