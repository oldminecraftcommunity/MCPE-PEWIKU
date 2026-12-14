#include <doctest/doctest.h>

#include "client/gui/components/DragScroll.h"

#include <initializer_list>

namespace {

// The area is 100 high and the content 300
DragScroll makeScroll() { return DragScroll(100, 300); }

void letFly(DragScroll& scroll, int64_t from, int milliseconds) {
    for (int ms = 0; ms <= milliseconds; ms += 16) scroll.update(from + ms);
}

} // namespace

TEST_CASE("Content that fits does not scroll") {
    DragScroll scroll(100, 100);
    CHECK_FALSE(scroll.canScroll());
    scroll.press(50, 0);
    scroll.drag(0, 50);
    CHECK_FALSE(scroll.isDragged());
    scroll.scrollBy(40);
    CHECK(scroll.getOffset() == 0);
}

TEST_CASE("Content follows a drag and stands still under a tap") {
    DragScroll scroll = makeScroll();
    scroll.press(80, 0);
    scroll.drag(77, 20);
    CHECK_FALSE(scroll.isDragged());
    CHECK(scroll.getOffset() == 0);
    scroll.drag(70, 40);
    CHECK(scroll.isDragged());
    CHECK(scroll.getOffset() == 0);
    scroll.drag(30, 60);
    CHECK(scroll.getOffset() == 40);
    // The pointer rested before the release
    scroll.release(1000);
    CHECK_FALSE(scroll.isDragged());
    letFly(scroll, 1000, 2000);
    CHECK(scroll.getOffset() == 40);
}

TEST_CASE("A flick throws the content and it stops") {
    DragScroll scroll = makeScroll();
    scroll.press(80, 0);
    scroll.drag(70, 16);
    scroll.drag(40, 48);
    scroll.release(64);
    const float released = scroll.getOffset();
    letFly(scroll, 64, 160);
    CHECK(scroll.getOffset() > released);
    letFly(scroll, 64, 5000);
    const float stopped = scroll.getOffset();
    CHECK(stopped <= 200);
    letFly(scroll, 6000, 1000);
    CHECK(scroll.getOffset() == stopped);
}

TEST_CASE("Content pulled over an end comes back to it") {
    for (const bool isTop : {true, false}) {
        DragScroll scroll = makeScroll();
        if (!isTop) scroll.scrollBy(500);
        const float end = isTop ? 0.f : 200.f;
        CHECK(scroll.getOffset() == end);
        const float direction = isTop ? 1.f : -1.f;
        scroll.press(50, 0);
        scroll.drag(50 + 10 * direction, 20);
        scroll.drag(50 + 50 * direction, 40);
        // It moves two times slower there
        CHECK(scroll.getOffset() == end - 20 * direction);
        scroll.release(1000);
        letFly(scroll, 1000, 5000);
        CHECK(scroll.getOffset() == end);
    }
}

TEST_CASE("The wheel and a new size keep the content inside the area") {
    DragScroll scroll = makeScroll();
    scroll.scrollBy(150);
    CHECK(scroll.getOffset() == 150);
    scroll.scrollBy(150);
    CHECK(scroll.getOffset() == 200);
    scroll.resize(100, 180);
    CHECK(scroll.getOffset() == 80);
    scroll.resize(100, 50);
    CHECK(scroll.getOffset() == 0);
}
