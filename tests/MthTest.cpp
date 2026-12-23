#include <doctest/doctest.h>

#include <cmath>
#include <limits>

#include "util/Mth.h"

TEST_CASE("Mth::sin and Mth::cos are close to std::sin and std::cos") {
    Mth::initMth();
    for (int i = -1000; i <= 1000; ++i) {
        const float x = i * 0.01f;
        CAPTURE(x);
        CHECK(std::fabs(Mth::sin(x) - std::sin(x)) < 0.001f);
        CHECK(std::fabs(Mth::cos(x) - std::cos(x)) < 0.001f);
    }
}

TEST_CASE("Mth::sin and Mth::cos convert arguments outside int like Java") {
    // Java's (int) gives 0 for NaN and saturates the rest: INT_MIN & 65535 is 0, INT_MAX & 65535 is 65535.
    Mth::initMth();
    const float scale = 65536.0f / Mth::TWO_PI;
    const float last = Mth::sin(65535.5f / scale); // the last table entry, sin(2π·65535/65536)
    REQUIRE(last < 0.0f);

    const float nan = std::numeric_limits<float>::quiet_NaN();
    const float inf = std::numeric_limits<float>::infinity();
    for (float x : {nan, -inf, -1e30f, -1e6f}) {
        CAPTURE(x);
        CHECK(Mth::sin(x) == 0.0f);
        CHECK(Mth::cos(x) == 0.0f);
    }
    for (float x : {inf, 1e30f, 1e6f}) {
        CAPTURE(x);
        CHECK(Mth::sin(x) == last);
        CHECK(Mth::cos(x) == last);
    }
}

TEST_CASE("Mth::invSqrt is close to 1 / std::sqrt") {
    for (float x : {0.0001f, 0.01f, 0.25f, 1.0f, 2.0f, 4.0f, 100.0f, 12345.0f, 1e9f}) {
        CAPTURE(x);
        CHECK(std::fabs(Mth::invSqrt(x) * std::sqrt(x) - 1.0f) < 0.002f);
    }
}

TEST_CASE("Mth::floor rounds down and saturates outside int") {
    CHECK(Mth::floor(2.5f) == 2);
    CHECK(Mth::floor(-2.5f) == -3);
    CHECK(Mth::floor(-3.0f) == -3);
    CHECK(Mth::floor(-0.5f) == -1);
    CHECK(Mth::floor(0.0f) == 0);

    const int intMin = std::numeric_limits<int>::min();
    const int intMax = std::numeric_limits<int>::max();
    const float inf = std::numeric_limits<float>::infinity();
    CHECK(Mth::floor(std::numeric_limits<float>::quiet_NaN()) == 0);
    CHECK(Mth::floor(-2147483648.0f) == intMin);
    for (float x : {-inf, -1e30f, -3e9f}) {
        CAPTURE(x);
        CHECK(Mth::floor(x) == intMin);
    }
    for (float x : {inf, 1e30f, 3e9f}) {
        CAPTURE(x);
        CHECK(Mth::floor(x) == intMax);
    }
}
