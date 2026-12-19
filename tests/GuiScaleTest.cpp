#include <doctest/doctest.h>

#include "client/gui/GuiScale.h"

namespace {

// A 24 inch monitor
int monitor(int width, int height, int sizeOption = 0) {
    return GuiScale::choose({width, height, 3.7f, false}, sizeOption).value;
}

int touched(int width, int height, float pixelsPerMillimeter) {
    return GuiScale::choose({width, height, pixelsPerMillimeter, true}, 0).value;
}

} // namespace

TEST_CASE("The interface scale follows both sides of the window") {
    CHECK(monitor(320, 240) == 1);
    CHECK(monitor(619, 313) == 2);
    CHECK(monitor(800, 480) == 3);
    CHECK(monitor(854, 480) == 3);
    CHECK(monitor(1280, 720) == 4);
    CHECK(monitor(1920, 1080) == 4);
    // Wide but low
    CHECK(monitor(1208, 482) == 3);
    CHECK(monitor(1164, 546) == 3);
    CHECK(monitor(1920, 300) == 1);
    // High but narrow
    CHECK(monitor(500, 900) == 2);
    // Large monitors
    CHECK(monitor(2560, 1440) == 5);
    CHECK(monitor(3840, 2160) == 8);
}

TEST_CASE("Buttons are large enough for a finger") {
    CHECK(touched(2400, 1080, 15.9f) == 5);
    CHECK(touched(3200, 1440, 20.6f) == 6);
    CHECK(touched(2048, 1536, 10.4f) == 5);
    // An interface that does not fit is worse than a small button
    CHECK(touched(800, 480, 20.f) == 3);
}

TEST_CASE("Screens get the smallest size that they need") {
    for (int width = GuiScale::MinWidth; width < 4000; width += 13) {
        for (int height = GuiScale::MinHeight; height < 2200; height += 7) {
            for (int sizeOption = -1; sizeOption <= 1; ++sizeOption) {
                const GuiScale scale = GuiScale::choose({width, height, 25.f, true}, sizeOption);
                if (scale.lengthOf(width) < GuiScale::MinWidth || scale.lengthOf(height) < GuiScale::MinHeight)
                    FAIL(width << "x" << height << " at " << scale.value);
            }
        }
    }
    CHECK(monitor(1, 1) == 1);
}

TEST_CASE("The size option takes one step") {
    CHECK(monitor(1280, 720, -1) == 3);
    CHECK(monitor(1920, 1080, -1) == 3);
    CHECK(monitor(1920, 1080, 1) == 5);
    CHECK(monitor(3840, 2160, -1) == 6);
    CHECK(monitor(3840, 2160, 1) == 10);
    // Not larger than what fits, not smaller than a window pixel
    CHECK(monitor(1280, 720, 1) == 4);
    CHECK(monitor(320, 240, -1) == 1);
}

TEST_CASE("Window pixels and pixels of the interface") {
    const GuiScale three(3);
    CHECK(three.lengthOf(1208) == 403);
    CHECK(three.lengthOf(1209) == 403);
    CHECK(three.lengthOf(1210) == 404);
    CHECK(three.wholeLengthOf(1209) == 403);
    CHECK(three.wholeLengthOf(1210) == 403);
    CHECK(three.wholeLengthOf(1212) == 404);
    CHECK(three.pixelAt(0) == 0);
    CHECK(three.pixelAt(2) == 0);
    CHECK(three.pixelAt(3) == 1);
    CHECK(three.pixelAt(-1) == -1);
    CHECK(three.pixelAt(-3) == -1);
    CHECK(three.pixelAt(-4) == -2);
    CHECK(three.toGui(604.f) == doctest::Approx(201.3333f));

    // A window pixel stays where it is, and the space between two goes to the left one
    for (int value = 1; value <= 10; ++value) {
        const GuiScale scale(value);
        for (int pixel = -50; pixel < 4000; ++pixel) {
            const float position = pixel / (float)value;
            if (scale.align(position) != position || scale.align(position + 0.6f / value) != position)
                FAIL("pixel " << pixel << " at " << value);
        }
    }
}

TEST_CASE("Numbers on items take a half of the usual text") {
    const int expected[] = {1, 1, 2, 2, 3, 3, 4, 4};
    for (int value = 1; value <= 8; ++value) {
        CHECK(GuiScale(value).countTextPixels() == expected[value - 1]);
        CHECK(GuiScale(value).nameTextPixels() >= GuiScale(value).countTextPixels());
    }
}
