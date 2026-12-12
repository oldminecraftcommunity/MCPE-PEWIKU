#include <doctest/doctest.h>
#include "client/gui/screens/StartMenuLayout.h"

TEST_CASE("0.11.1 main menu uses final render positions in logical pixels") {
    const auto m = StartMenuLayout::calculate(400, 240, 512, 64);
    CHECK(m.title.x == 0);
    CHECK(m.title.y == 12);
    CHECK(m.title.w == 400);
    CHECK(m.title.h == 50);
    CHECK(m.play.x == 150);
    CHECK(m.play.y == 130);
    CHECK(m.play.w == 100);
    CHECK(m.play.h == 30);
    CHECK(m.settings.x == 370);
    CHECK(m.settings.y == 210);
    CHECK(m.settings.w == 28);
    CHECK(m.settings.h == 28);
    CHECK(m.language.x == 339);
    CHECK(m.language.y == 210);
    CHECK(m.language.w == 28);
    CHECK(m.language.h == 28);
}

TEST_CASE("0.11.1 title caps at native width and truncates odd dimensions") {
    const auto wide = StartMenuLayout::calculate(641, 361, 512, 64);
    CHECK(wide.title.x == 64);
    CHECK(wide.title.w == 512);
    CHECK(wide.title.h == 64);
    CHECK(wide.play.x == 270);
    CHECK(wide.play.y == 190);
    const auto narrow = StartMenuLayout::calculate(319, 201, 512, 64);
    CHECK(narrow.title.x == 0);
    CHECK(narrow.title.h == 39);
    CHECK(narrow.language.x + narrow.language.w + 3 == narrow.settings.x);
    CHECK(StartMenuLayout::calculate(512, 384, 0, 0).title.h == 0);
}
