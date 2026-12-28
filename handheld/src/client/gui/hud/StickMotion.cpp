#include "StickMotion.h"

#include <algorithm>
#include <cmath>

void StickMotion::pull(Point thumb, float farthest) {
    isPulled = true;
    target = thumb;
    const float length = std::hypot(thumb.x, thumb.y);
    if (length <= 1) return;
    // Behind the edge the knob is slower than the thumb, then slower and slower
    constexpr float FirstSpeed = 0.55f;
    const float reach = farthest - 1, over = length - 1;
    const float share = (1 + reach * over / (over + reach / FirstSpeed)) / length;
    target = {thumb.x * share, thumb.y * share};
}

void StickMotion::letGo() {
    isPulled = false;
    target = {};
}

void StickMotion::update(float seconds) {
    // Radians per second, and the damping: with 1 a spring stops without going too far
    constexpr float FollowFrequency = 55, ReturnFrequency = 32, ShadeFrequency = 26;
    constexpr float FollowDamping = 1, ReturnDamping = 0.5f, ShadeDamping = 0.7f;
    constexpr float LongestFrame = 0.25f, Step = 1 / 500.f;

    for (float left = (std::min)(seconds, LongestFrame); left > 0; left -= Step) {
        const float step = (std::min)(left, Step);
        if (isPulled)
            knob.update(target, FollowFrequency, FollowDamping, step);
        else
            knob.update(target, ReturnFrequency, ReturnDamping, step);
        shade.update(knob.place, ShadeFrequency, ShadeDamping, step);
    }
}

void StickMotion::Spring::update(Point target, float frequency, float damping, float seconds) {
    const auto move = [&](float& place, float& speed, float to) {
        speed += (frequency * frequency * (to - place) - 2 * damping * frequency * speed) * seconds;
        place += speed * seconds;
    };
    move(place.x, speed.x, target.x);
    move(place.y, speed.y, target.y);
}
