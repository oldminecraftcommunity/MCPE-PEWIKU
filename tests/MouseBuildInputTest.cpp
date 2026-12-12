#include <doctest/doctest.h>

#include "client/player/input/MouseBuildInput.h"
#include "platform/input/Mouse.h"

TEST_CASE("A held right button repeats the click, the click itself is not repeated") {
    Mouse::reset();
    MouseBuildInput input;
    BuildActionIntention intention;
    auto buildsInTicks = [&](int ticks) {
        int builds = 0;
        for (int i = 0; i < ticks; ++i)
            builds += input.tickBuild(nullptr, &intention);
        return builds;
    };

    Mouse::feed(MouseAction::ACTION_RIGHT, MouseAction::DATA_DOWN, 0, 0);
    CHECK(buildsInTicks(10) == 0);
    CHECK(buildsInTicks(1) == 1);
    CHECK(intention.isBuild());
    CHECK(buildsInTicks(20) == 2);

    Mouse::feed(MouseAction::ACTION_RIGHT, MouseAction::DATA_UP, 0, 0);
    CHECK(buildsInTicks(20) == 0);
    Mouse::reset();
}
