#include <doctest/doctest.h>

#include "client/gui/components/ProgressBarLayout.h"
#include "client/gui/screens/loading/LoadingState.h"

using Loading::Purpose;
using Loading::Stage;

TEST_CASE("The steps of a progress bar share its width in order") {
    for (int width = 20; width <= 300; width += 7) {
        for (int count = 1; count <= 6; ++count) {
            const IntRectangle bar(5, 7, width, 10);
            int x = bar.x;
            for (int i = 0; i < count; ++i) {
                const IntRectangle step = ProgressBarLayout::step(bar, count, i);
                CHECK(step.x == x);
                CHECK(step.y == bar.y);
                CHECK(step.h == bar.h);
                CHECK(step.w >= (width - ProgressBarLayout::Gap * (count - 1)) / count);
                x = step.right() + ProgressBarLayout::Gap;
            }
            CHECK(x - ProgressBarLayout::Gap == bar.right());
        }
    }
}

TEST_CASE("A fill shows from the width of its borders and stays in its track") {
    using ProgressBarLayout::fill;
    CHECK(fill(100, -1) == 0);
    CHECK(fill(100, 0.03f) == 0);
    CHECK(fill(100, 0.04f) == 4);
    CHECK(fill(100, 0.5f) == 50);
    CHECK(fill(100, 1) == 100);
    CHECK(fill(100, 2) == 100);
}

TEST_CASE("A runner goes from one end of its track to the other") {
    using ProgressBarLayout::runner;
    for (int track : {3, 6, 40, 151}) {
        int leftmost = track, rightmost = 0;
        for (int i = 0; i < 400; ++i) {
            const auto span = runner(track, i * 0.01);
            CHECK(span.width > 0);
            CHECK(span.x >= 0);
            CHECK(span.x + span.width <= track);
            if (span.x < leftmost) leftmost = span.x;
            if (span.x + span.width > rightmost) rightmost = span.x + span.width;
        }
        CHECK(leftmost == 0);
        CHECK(rightmost == track);
    }
    CHECK(runner(90, 0).x == 0);
    CHECK(runner(90, ProgressBarLayout::RunnerPeriod / 2).x == 60);
}

TEST_CASE("The stages of loading fill the bar step by step") {
    for (Purpose purpose : {Purpose::NewWorld, Purpose::SavedWorld, Purpose::Server}) {
        const bool isServer = purpose == Purpose::Server;
        const Stage first = isServer ? Stage::Connecting : Stage::Terrain;
        const Stage last = isServer ? Stage::ReceivingWorld : Stage::Preparing;
        int step = 0;
        CHECK(Loading::stepOf(first, purpose) == 0);
        for (int stage = (int)first; stage <= (int)last; ++stage) {
            const int next = Loading::stepOf((Stage)stage, purpose);
            CHECK(next >= step);
            CHECK(next <= step + 1);
            step = next;
        }
        CHECK(step == Loading::stepCount(purpose) - 1);
        CHECK(Loading::stepOf(Stage::Done, purpose) == Loading::stepCount(purpose));
    }
}

TEST_CASE("The loading screen does not go back to a passed stage") {
    const Loading::State preparing = { Stage::Preparing };
    const Loading::State terrain = { Stage::Terrain, 99, 100 };
    CHECK(Loading::advance(preparing, terrain) == preparing);
    CHECK(Loading::advance(terrain, preparing) == preparing);
    const Loading::State chunks = { Stage::ReceivingWorld, 40, 256 };
    const Loading::State more = { Stage::ReceivingWorld, 72, 256 };
    CHECK(Loading::advance(chunks, more) == more);
    CHECK(more.fraction() == doctest::Approx(72 / 256.0));
    CHECK(preparing.fraction() < 0);
}

TEST_CASE("The time of loading reads as a clock") {
    CHECK(Loading::formatTime(0) == "0:00");
    CHECK(Loading::formatTime(7) == "0:07");
    CHECK(Loading::formatTime(65) == "1:05");
    CHECK(Loading::formatTime(750) == "12:30");
    CHECK(Loading::formatTime(3723) == "1:02:03");
}
