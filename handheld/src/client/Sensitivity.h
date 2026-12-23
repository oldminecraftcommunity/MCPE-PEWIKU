#pragma once

#include "../util/Mth.h"

#include <cmath>

// The sensitivity slider, from 0 to 1, and how fast it lets a mouse or a finger turn the camera
namespace Sensitivity {

inline float toSpeed(float slider) {
    const float curve = slider * 0.6f + 0.2f;
    return curve * curve * curve * 8;
}

inline float fromSpeed(float speed) {
    return Mth::clamp((std::cbrt(speed / 8) - 0.2f) / 0.6f, 0.0f, 1.0f);
}

constexpr float DefaultForMouse = 0.25f;

// The same movement of a finger turns the camera by the same angle on every screen
inline float defaultForTouch(float pixelsPerMillimeter) {
    constexpr float SpeedPerMillimeter = 11.0f;
    return fromSpeed(SpeedPerMillimeter / pixelsPerMillimeter);
}

} // namespace Sensitivity
