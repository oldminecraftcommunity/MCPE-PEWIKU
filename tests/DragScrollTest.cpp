#include <doctest/doctest.h>

#include "client/gui/components/DragScroll.h"

#include <initializer_list>

namespace {

// The area is 100 high and the content 300
DragScroll makeScroll() {
    return DragScroll(100, 300);
}

void letFly(DragScroll& scroll, double from, int milliseconds) {
    for (int ms = 0; ms <= milliseconds; ms += 16)
        scroll.update(0, from + ms);
}

} // namespace

TEST_CASE("Content that fits gives way to a drag and comes back") {
    DragScroll scroll(100, 60);
    CHECK_FALSE(scroll.canScroll());
    scroll.scrollBy(40);
    CHECK(scroll.getOffset() == 0);
    scroll.press(50, 0);
    scroll.update(40, 20);
    scroll.update(20, 50);
    CHECK(scroll.isDragged());
    CHECK(scroll.getOffset() == 12.5f);
    CHECK(scroll.release(20, 1000));
    letFly(scroll, 1000, 5000);
    CHECK(scroll.getOffset() == 0);
}

TEST_CASE("Content follows a drag and stands still under a tap") {
    DragScroll scroll = makeScroll();
    scroll.press(80, 0);
    scroll.update(77, 20);
    CHECK_FALSE(scroll.isDragged());
    CHECK(scroll.getOffset() == 0);
    scroll.update(70, 40);
    CHECK(scroll.isDragged());
    CHECK(scroll.getOffset() == 5);
    scroll.update(30, 60);
    CHECK(scroll.getOffset() == 45);
    // The pointer rested before the release
    scroll.update(30, 900);
    CHECK(scroll.release(30, 1000));
    CHECK_FALSE(scroll.isDragged());
    letFly(scroll, 1000, 2000);
    CHECK(scroll.getOffset() == 45);
}

TEST_CASE("A press and a release between two frames") {
    DragScroll tap = makeScroll();
    tap.press(80, 0);
    CHECK_FALSE(tap.release(78, 0));
    CHECK(tap.getOffset() == 0);
    DragScroll drag = makeScroll();
    drag.press(80, 0);
    CHECK(drag.release(60, 0));
    CHECK(drag.getOffset() == 15);
    CHECK_FALSE(drag.release(60, 0));
}

TEST_CASE("A flick throws the content and it stops") {
    DragScroll scroll = makeScroll();
    scroll.press(80, 0);
    scroll.update(70, 16);
    scroll.update(40, 48);
    CHECK(scroll.release(40, 64));
    const float released = scroll.getOffset();
    letFly(scroll, 64, 160);
    CHECK(scroll.getOffset() > released);
    letFly(scroll, 64, 5000);
    const float stopped = scroll.getOffset();
    CHECK(stopped <= 200);
    letFly(scroll, 6000, 1000);
    CHECK(scroll.getOffset() == stopped);
}

TEST_CASE("A press on flying content only stops it") {
    DragScroll scroll(100, 2000);
    CHECK_FALSE(scroll.press(80, 0));
    scroll.update(40, 40);
    CHECK(scroll.release(40, 50));
    letFly(scroll, 50, 160);
    CHECK(scroll.press(50, 210));
    const float stopped = scroll.getOffset();
    CHECK_FALSE(scroll.release(50, 230));
    letFly(scroll, 230, 1000);
    CHECK(scroll.getOffset() == stopped);
    CHECK_FALSE(scroll.press(50, 2000));
}

TEST_CASE("Content that has almost stopped takes a press as standing content does") {
    DragScroll scroll(100, 2000);
    scroll.press(80, 0);
    scroll.update(40, 40);
    scroll.release(40, 50);
    DragScroll late = scroll;
    letFly(scroll, 50, 5000);
    letFly(late, 50, 1200);
    CHECK(late.getOffset() != scroll.getOffset());
    CHECK_FALSE(late.press(50, 1300));
}

TEST_CASE("The first movement shows what a finger drags") {
    CHECK(getDragDirection(0, 0) == DragDirection::Unclear);
    CHECK(getDragDirection(4, -4) == DragDirection::Unclear);
    CHECK(getDragDirection(-5, 4) == DragDirection::Sideways);
    CHECK(getDragDirection(20, 6) == DragDirection::Sideways);
    CHECK(getDragDirection(6, -20) == DragDirection::UpOrDown);
    CHECK(getDragDirection(7, 7) == DragDirection::UpOrDown);
}

TEST_CASE("Content pulled over an end comes back to it") {
    for (const bool isTop : {true, false}) {
        DragScroll scroll = makeScroll();
        if (!isTop) scroll.scrollBy(500);
        const float end = isTop ? 0.f : 200.f;
        CHECK(scroll.getOffset() == end);
        const float direction = isTop ? 1.f : -1.f;
        scroll.press(50, 0);
        scroll.update(50 + 10 * direction, 20);
        scroll.update(50 + 50 * direction, 40);
        // It moves two times slower there
        CHECK(scroll.getOffset() == end - 22.5f * direction);
        scroll.release(50 + 50 * direction, 1000);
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

TEST_CASE("A drag keeps every window pixel, including the release") {
    DragScroll scroll = makeScroll();
    scroll.press(80.4f, 0);
    scroll.update(75.4f, 16);
    CHECK(scroll.isDragged());
    for (int i = 1; i < 50; ++i) {
        scroll.update(75.4f - i / 5.f, 16 + i);
        CHECK(scroll.getOffset() == doctest::Approx(i / 5.f));
    }
    CHECK(scroll.release(65.4f, 70));
    CHECK(scroll.getOffset() == doctest::Approx(10.f));
}

TEST_CASE("A quick drag travels the same distance with or without intermediate frames") {
    DragScroll quick = makeScroll(), slow = makeScroll();
    quick.press(85, 0);
    slow.press(85, 0);
    quick.update(20, 65);
    for (int i = 1; i <= 65; ++i)
        slow.update(float(85 - i), i);
    CHECK(quick.getOffset() == slow.getOffset());
    CHECK(quick.getOffset() == 60);
}

TEST_CASE("A fast flick moves on every frame at high refresh rates") {
    DragScroll scroll(100, 2000);
    scroll.press(150, 0);
    scroll.update(45, 50);
    REQUIRE(scroll.release(45, 50));
    float previous = scroll.getOffset();
    for (int i = 1; i <= 30; ++i) {
        scroll.update(0, 50 + i * 1000.0 / 144);
        const float delta = scroll.getOffset() - previous;
        CHECK(delta > 6);
        CHECK(delta < 14);
        previous = scroll.getOffset();
    }
}

TEST_CASE("A flick and its return follow the same path across frame rates") {
    for (int height : {100, 300, 2000}) {
        DragScroll start(100, height);
        start.press(150, 0);
        start.update(45, 50);
        start.release(45, 50);
        for (int fps : {30, 60, 90, 144, 240}) {
            auto scroll = start;
            for (int frame = 1; frame <= fps * 5; ++frame) {
                const double time = 50 + frame * 1000.0 / fps;
                scroll.update(0, time);
                auto single = start;
                single.update(0, time);
                CHECK(scroll.getOffset() == doctest::Approx(single.getOffset()).epsilon(0.0001));
            }
            CHECK(scroll.getOffset() == (height == 2000 ? 700 : height - 100));
        }
    }
}

TEST_CASE("Content stays at its end when more is added") {
    DragScroll scroll(100, 60);
    CHECK(scroll.isAtEnd());
    scroll.resize(100, 300);
    CHECK_FALSE(scroll.isAtEnd());
    scroll.moveToEnd();
    CHECK(scroll.isAtEnd());
    CHECK(scroll.getOffset() == 200);
    scroll.scrollBy(-10);
    CHECK_FALSE(scroll.isAtEnd());
}

TEST_CASE("The scroll bar is bright while the content moves, then it fades") {
    DragScroll scroll = makeScroll();
    scroll.update(0, 1000);
    CHECK(scroll.getBrightness() == 0);
    scroll.scrollBy(10);
    scroll.update(0, 1100);
    CHECK(scroll.getBrightness() == 1);
    scroll.update(0, 1600);
    CHECK(scroll.getBrightness() == 1);
    scroll.update(0, 2200);
    CHECK(scroll.getBrightness() == doctest::Approx(0.5f));
    scroll.update(0, 2800);
    CHECK(scroll.getBrightness() == 0);

    // A finger that rests on the content holds it, too
    scroll.press(50, 3000);
    scroll.update(30, 3100);
    scroll.update(30, 9000);
    CHECK(scroll.getBrightness() == 1);
}
