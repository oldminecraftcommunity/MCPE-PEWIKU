#include <doctest/doctest.h>

#include "client/gui/screens/inventory/FigurePose.h"

#include <algorithm>
#include <cmath>
#include <numbers>

namespace {

struct Reach {
    float body = 0, head = 0, headTilt = 0, least = 100, most = 0;
};

Reach measure(double from) {
    Reach reach;
    for (double time = from; time < from + 60; time += 0.05) {
        const FigurePose pose = FigurePose::at(time);
        reach.body = (std::max)(reach.body, std::abs(pose.bodyTurn));
        reach.head = (std::max)(reach.head, std::abs(pose.headTurn - pose.bodyTurn));
        reach.headTilt = (std::max)(reach.headTilt, std::abs(pose.headTilt));
        reach.least = (std::min)(reach.least, pose.walk);
        reach.most = (std::max)(reach.most, pose.walk);
    }
    return reach;
}

} // namespace

TEST_CASE("The figure moves as widely after many hours as at first") {
    constexpr double Step = 2 * std::numbers::pi / FigurePose::StepAngle;
    for (const double hours : {0., 1., 20., 500.}) {
        CAPTURE(hours);
        const Reach reach = measure(hours * 3600);
        CHECK(reach.body == doctest::Approx(10).epsilon(0.01));
        CHECK(reach.head == doctest::Approx(9).epsilon(0.01));
        CHECK(reach.headTilt == doctest::Approx(5).epsilon(0.01));
        CHECK(reach.least < 0.05 * Step);
        CHECK(reach.most > 0.95 * Step);
        CHECK(reach.most <= static_cast<float>(Step));
    }
}

TEST_CASE("The figure never jumps between two frames") {
    constexpr double Start = 90000, Frame = 1 / 60.;
    FigurePose last = FigurePose::at(Start);
    for (int i = 1; i < 2000; ++i) {
        const FigurePose pose = FigurePose::at(Start + i * Frame);
        CHECK(std::abs(pose.headTurn - last.headTurn) < 0.5f);
        const auto swing = [](const FigurePose& of) { return std::cos(of.walk * FigurePose::StepAngle); };
        CHECK(std::abs(swing(pose) - swing(last)) < 0.06);
        last = pose;
    }
}
