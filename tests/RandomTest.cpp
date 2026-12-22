#include <doctest/doctest.h>

#include <cstdint>
#include <random>

#include "util/Random.h"

TEST_CASE("Random gives the same numbers as std::mt19937 with the same seed") {
    for (long seed : {0L, 1L, 5489L, 12345L, -987654321L, 2147483647L}) {
        CAPTURE(seed);
        Random random(seed);
        std::mt19937 reference(static_cast<std::uint32_t>(seed));
        for (int i = 0; i < 1000; ++i) {
            CAPTURE(i);
            REQUIRE(random.nextInt() == static_cast<int>(reference() >> 1));
        }
    }
}

TEST_CASE("Random::nextInt(n) and nextFloat take the full 32-bit output") {
    Random random(42);
    std::mt19937 reference(42);
    for (int i = 0; i < 1000; ++i) {
        CAPTURE(i);
        REQUIRE(random.nextInt(100) == static_cast<int>(reference() % 100));
        REQUIRE(random.nextFloat() == static_cast<float>(reference() * (1.0 / 4294967296.0)));
    }
}

TEST_CASE("Random gives the 10000th number that the C++ standard requires of std::mt19937") {
    // [rand.predef]: the 10000th call of a default-constructed std::mt19937 returns 4123659995.
    Random random(5489);
    int value = 0;
    for (int i = 0; i < 10000; ++i)
        value = random.nextInt();
    CHECK(value == static_cast<int>(4123659995u >> 1));
}

TEST_CASE("nextIntDifference subtracts the second number from the first") {
    Random random(5), same(5);
    for (int i = 0; i < 20; ++i) {
        const int first = same.nextInt(32);
        const int second = same.nextInt(32);
        CHECK(random.nextIntDifference(32) == first - second);
    }
}
