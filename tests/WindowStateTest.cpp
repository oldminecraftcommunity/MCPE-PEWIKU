#include <doctest/doctest.h>

#include "platform/WindowState.h"

#include <sstream>

TEST_CASE("The window state comes back after a restart") {
    WindowState closed;
    closed.fullscreen = false;
    closed.maximized = true;
    closed.x = -1200;
    closed.y = 40;
    closed.width = 1000;
    closed.height = 700;

    std::stringstream file;
    closed.write(file);
    WindowState opened;
    opened.read(file);
    CHECK_FALSE(opened.fullscreen);
    CHECK(opened.maximized);
    CHECK(opened.x == -1200);
    CHECK(opened.y == 40);
    CHECK(opened.width == 1000);
    CHECK(opened.height == 700);
}

TEST_CASE("Without a window state the game is fullscreen") {
    std::stringstream broken("window?");
    WindowState state;
    state.read(broken);
    CHECK(state.fullscreen);
    CHECK_FALSE(state.hasPlace());
}
