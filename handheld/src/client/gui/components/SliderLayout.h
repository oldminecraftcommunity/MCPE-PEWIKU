#pragma once

// The whole width takes clicks, the thumb stops ten pixels before the right edge
namespace SliderLayout {
inline float clamp(float value) {
    return value < 0 ? 0 : value > 1 ? 1 : value;
}
inline float percentage(int x, int width, int pointer) {
    return clamp(float(pointer - x) / width);
}
inline int thumb(int width, float percentage) {
    return int((width - 10) * clamp(percentage));
}
inline int nearestStep(float percentage, int count) {
    return int(clamp(percentage) * (count - 1) + 0.5f);
}
} // namespace SliderLayout
