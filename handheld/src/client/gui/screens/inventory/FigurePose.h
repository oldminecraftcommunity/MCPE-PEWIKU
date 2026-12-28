#pragma once

#include <cmath>
#include <numbers>

// How the player of the armor page stands at some moment: walks in place, turns and looks around, always alike
struct FigurePose {
    // HumanoidModel turns Mob::walkAnimPos into the angle of a step with this number
    static constexpr double StepAngle = 0.6662;
    static constexpr float WalkSpeed = 0.25f; // how wide the steps are

    float bodyTurn, headTurn, headTilt; // in degrees
    float walk;                         // for Mob::walkAnimPos

    static FigurePose at(double seconds) {
        constexpr double Circle = 2 * std::numbers::pi;
        constexpr double TurnTime = 6.5, NodTime = 9, StepTime = 1.9;
        constexpr double BodyTurn = 10, HeadTurn = 9, HeadTilt = 5;
        const auto swing = [&](double time, double late = 0) { return std::sin(Circle * (seconds / time - late)); };

        FigurePose pose;
        const double body = BodyTurn * swing(TurnTime);
        pose.bodyTurn = static_cast<float>(body);
        // The head turns first and the body goes after it
        pose.headTurn = static_cast<float>(body + HeadTurn * swing(TurnTime, -0.08));
        pose.headTilt = static_cast<float>(HeadTilt * swing(NodTime));
        // Within one step, so that a float is exact enough after many hours
        pose.walk = static_cast<float>(std::fmod(seconds / StepTime, 1) * Circle / StepAngle);
        return pose;
    }
};
