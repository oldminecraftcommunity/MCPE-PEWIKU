#include <doctest/doctest.h>

#include "world/entity/MovementBuffer.h"

namespace {
MovementBuffer::State at(float x, float yRot = 0) {
    MovementBuffer::State state;
    state.x = x;
    state.yRot = yRot;
    return state;
}

// Moves 0.1 s apart, one block each
MovementBuffer walk(int count) {
    MovementBuffer buffer;
    for (int i = 0; i < count; i++)
        buffer.add(i * 0.1, at((float)i));
    return buffer;
}
} // namespace

TEST_CASE("MovementBuffer shows nothing before a move comes") {
    MovementBuffer buffer;
    MovementBuffer::State state;
    CHECK_FALSE(buffer.get(1, state));
}

TEST_CASE("MovementBuffer shows the entity between two moves, a little in the past") {
    MovementBuffer buffer = walk(6);
    const double delay = buffer.getDelay();
    CHECK(delay == doctest::Approx(0.1 + MovementBuffer::DelayMargin));

    MovementBuffer::State state;
    REQUIRE(buffer.get(0.5, state));
    CHECK(state.x == doctest::Approx((0.5 - delay) * 10));

    // Halfway between the last two moves
    REQUIRE(buffer.get(0.45 + delay, state));
    CHECK(state.x == doctest::Approx(4.5));
}

TEST_CASE("MovementBuffer stays at the last move, then leaves the entity to itself") {
    MovementBuffer buffer = walk(3);
    MovementBuffer::State state;
    REQUIRE(buffer.get(0.2 + buffer.getDelay() + 0.1, state));
    CHECK(state.x == 2);
    CHECK_FALSE(buffer.get(0.2 + buffer.getDelay() + MovementBuffer::MaxGap + 0.01, state));
}

TEST_CASE("MovementBuffer starts a still entity from where it stood") {
    MovementBuffer buffer = walk(3);
    // It stood at 2 for a second, then moved on
    buffer.add(1.2, at(3));
    MovementBuffer::State state;
    REQUIRE(buffer.get(1.2, state));
    CHECK(state.x == 2);
    REQUIRE(buffer.get(1.2 + buffer.getDelay(), state));
    CHECK(state.x == 3);
}

TEST_CASE("MovementBuffer jumps to a far place at once") {
    MovementBuffer buffer = walk(3);
    CHECK_FALSE(buffer.add(0.3, at(2 + MovementBuffer::MaxStep + 1)));
    MovementBuffer::State state;
    REQUIRE(buffer.get(0.3, state));
    CHECK(state.x == 2 + MovementBuffer::MaxStep + 1);
}

TEST_CASE("MovementBuffer turns the short way round") {
    MovementBuffer buffer;
    buffer.add(0, at(0, 170));
    buffer.add(0.1, at(0, -170));
    MovementBuffer::State state;
    REQUIRE(buffer.get(0.05 + buffer.getDelay(), state));
    CHECK(state.yRot == doctest::Approx(180));
}

TEST_CASE("MovementBuffer waits longer for moves that come less often") {
    MovementBuffer frequent = walk(5);
    MovementBuffer rare;
    for (int i = 0; i < 5; i++)
        rare.add(i * 0.2, at((float)i));
    CHECK(rare.getDelay() > frequent.getDelay());
    CHECK(rare.getDelay() <= MovementBuffer::MaxDelay);
}
