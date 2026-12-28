#include <doctest/doctest.h>

#include "client/gui/hud/StickMotion.h"

#include <algorithm>
#include <cmath>

namespace {

constexpr float Farthest = 1.84f;

void run(StickMotion& stick, float seconds, int framesPerSecond = 60) {
    for (int i = 0; i < std::lround(seconds * static_cast<float>(framesPerSecond)); ++i)
        stick.update(1.f / static_cast<float>(framesPerSecond));
}

} // namespace

TEST_CASE("The knob goes after the thumb and stops under it") {
    StickMotion stick;
    stick.pull({0.6f, -0.3f}, Farthest);
    run(stick, 1 / 60.f);
    CHECK(stick.getKnob().x > 0.05f);
    CHECK(stick.getKnob().x < 0.4f);
    // The shade is later
    CHECK(stick.getShade().x < stick.getKnob().x);
    run(stick, 0.3f);
    CHECK(stick.getKnob().x == doctest::Approx(0.6).epsilon(0.01));
    CHECK(stick.getKnob().y == doctest::Approx(-0.3).epsilon(0.01));
    CHECK(stick.getShade().x == doctest::Approx(0.6).epsilon(0.02));
}

TEST_CASE("The knob leaves the circle, slower and slower for a farther thumb") {
    float last = 1;
    for (const float thumb : {1.2f, 1.5f, 2.f, 3.f, 40.f}) {
        CAPTURE(thumb);
        StickMotion stick;
        stick.pull({0, thumb}, Farthest);
        run(stick, 1);
        CHECK(stick.getKnob().x == 0);
        CHECK(stick.getKnob().y > last);
        CHECK(stick.getKnob().y < Farthest);
        last = stick.getKnob().y;
    }
}

TEST_CASE("The knob springs back over the middle and is still soon") {
    StickMotion stick;
    stick.pull({1, 0}, Farthest);
    run(stick, 1);
    stick.letGo();
    run(stick, 0.1f);
    CHECK(stick.getKnob().x < 0);
    float farthest = 0;
    for (int i = 0; i < 30; ++i) {
        run(stick, 1 / 60.f);
        farthest = (std::min)(farthest, stick.getKnob().x);
    }
    CHECK(farthest > -0.2f);
    CHECK(std::abs(stick.getKnob().x) < 0.002f);
}

TEST_CASE("The knob moves alike at every frame rate, also after a long frame") {
    const auto getPlace = [](int framesPerSecond) {
        StickMotion stick;
        stick.pull({1, 0}, Farthest);
        run(stick, 0.05f, framesPerSecond);
        return stick.getKnob().x;
    };
    CHECK(getPlace(20) == doctest::Approx(getPlace(240)).epsilon(0.05));
    CHECK(getPlace(60) == doctest::Approx(getPlace(240)).epsilon(0.05));

    StickMotion stick;
    stick.pull({1, 1}, Farthest);
    stick.update(1000);
    CHECK(stick.getKnob().x == doctest::Approx(stick.getKnob().y));
    CHECK(std::hypot(stick.getKnob().x, stick.getKnob().y) < Farthest);
    stick.reset();
    CHECK(stick.getKnob().x == 0);
}
