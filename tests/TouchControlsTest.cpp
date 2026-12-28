#include <doctest/doctest.h>

#include "client/gui/hud/HotbarLayout.h"
#include "client/gui/hud/TouchControlsLayout.h"
#include "client/player/input/touchscreen/TouchControls.h"

#include <algorithm>
#include <array>
#include <string>
#include <vector>

namespace {

using enum TouchButton;
using Style = TouchControlsLayout::Style;

struct Phone {
    int width, height;
    float pixelsPerMillimeter;
};

constexpr Phone Usual = {1920, 1080, 17.4f}, Long = {2400, 1080, 15.8f}, Tablet = {2048, 1536, 10.4f},
                Old = {1024, 768, 6.4f};

GuiScale getScale(const Phone& phone, int sizeOption) {
    return GuiScale::choose({phone.width, phone.height, phone.pixelsPerMillimeter, true}, sizeOption);
}

TouchControlsLayout layOut(const Phone& phone, const Style& style = {}, int sizeOption = 0) {
    const GuiScale::Window window = {phone.width, phone.height, phone.pixelsPerMillimeter, true};
    return {phone.width, phone.height, getScale(phone, sizeOption), GuiScale::suggest(window).getStep(), style};
}

std::string name(const IntRectangle& r) {
    return std::to_string(r.x) + "," + std::to_string(r.y) + " " + std::to_string(r.w) + "x" + std::to_string(r.h);
}

struct Expected {
    TouchButton button;
    int x, y, size;
};

void check(const TouchControlsLayout& layout, const std::vector<Expected>& buttons) {
    for (const Expected& expected : buttons) {
        CAPTURE(static_cast<int>(expected.button));
        CHECK(
            name(layout.get(expected.button)) ==
            name(IntRectangle(expected.x, expected.y, expected.size, expected.size))
        );
    }
}

bool overlap(const IntRectangle& a, const IntRectangle& b) {
    return a.x < b.right() && b.x < a.right() && a.y < b.bottom() && b.y < a.bottom();
}

// Fingers on the controls of a usual phone
class Thumbs
{
public:
    explicit Thumbs(const Style& style = {}) : controls(layOut(Usual, style)) {}

    void press(int id, TouchButton button) { press(id, getX(button), getY(button)); }
    void press(int id, int x, int y) {
        fingers.push_back({id, x, y, true, true});
        update();
    }
    void slide(int id, TouchButton button) { slide(id, getX(button), getY(button)); }
    void slide(int id, int x, int y) {
        find(id).x = x;
        find(id).y = y;
        update();
    }
    void lift(int id) {
        find(id).isDown = false;
        update();
    }
    // So fast that both ends fall between two updates
    void tap(TouchButton button) {
        fingers.push_back({9, getX(button), getY(button), true, false});
        update();
    }
    void update() {
        controls.update(fingers, isFlying, isInWater);
        std::erase_if(fingers, [](const TouchControls::Finger& finger) { return !finger.isDown; });
        for (TouchControls::Finger& finger : fingers)
            finger.isPressed = false;
    }

    int getX(TouchButton button) const {
        return controls.getLayout().get(button).x + controls.getLayout().get(button).w / 2;
    }
    int getY(TouchButton button) const {
        return controls.getLayout().get(button).y + controls.getLayout().get(button).h / 2;
    }

    TouchControls controls;
    bool isFlying = false, isInWater = false;

private:
    TouchControls::Finger& find(int id) {
        const auto finger =
            std::find_if(fingers.begin(), fingers.end(), [&](const auto& other) { return other.id == id; });
        REQUIRE(finger != fingers.end());
        return *finger;
    }

    std::vector<TouchControls::Finger> fingers;
};

Style withStick() {
    Style style;
    style.walk = WalkControl::Stick;
    return style;
}

Style withJumpInTheMiddle() {
    Style style;
    style.isJumpSwapped = true;
    return style;
}

} // namespace

TEST_CASE("The touch controls stand as they were drawn") {
    check(
        layOut(Usual), {
                           {Up, 170, 660, 120},
                           {Left, 40, 790, 120},
                           {Right, 300, 790, 120},
                           {Down, 170, 920, 120},
                           {UpLeft, 40, 660, 120},
                           {UpRight, 300, 660, 120},
                           {Sneak, 170, 790, 120},
                           {Jump, 1760, 790, 120},
                           {Rise, 1760, 790, 120},
                           {Fall, 1760, 920, 120},
                           {StopFlying, 1772, 664, 96},
                           {Pause, 1800, 20, 100},
                           {Chat, 1690, 20, 100},
                       }
    );
    check(
        layOut(Usual, withJumpInTheMiddle()), {{Sneak, 1760, 790, 120}, {Jump, 170, 790, 120}, {Rise, 1760, 790, 120}}
    );

    Style style;
    style.isLeftHanded = true;
    check(
        layOut(Usual, style), {{Jump, 40, 790, 120},
                               {Up, 1630, 660, 120},
                               {Left, 1500, 790, 120},
                               {Sneak, 1630, 790, 120},
                               {Pause, 1800, 20, 100}}
    );
    style = {};
    style.size = -1;
    check(
        layOut(Usual, style), {{Up, 144, 736, 96},
                               {Left, 40, 840, 96},
                               {Rise, 1784, 840, 96},
                               {Fall, 1784, 944, 96},
                               {StopFlying, 1784, 720, 96}}
    );
    style.size = 1;
    check(
        layOut(Usual, style), {{Up, 196, 584, 144},
                               {Left, 40, 740, 144},
                               {Rise, 1736, 740, 144},
                               {Fall, 1736, 896, 144},
                               {StopFlying, 1748, 584, 120}}
    );
}

TEST_CASE("The stick stands as it was drawn") {
    TouchControlsLayout layout = layOut(Usual, withStick());
    CHECK(name(layout.getWalkArea()) == "40,690 350x350");
    check(
        layout, {{Jump, 1760, 740, 120}, {Sneak, 1760, 870, 120}, {Rise, 1760, 740, 120}, {StopFlying, 1772, 614, 96}}
    );
    CHECK(layout.getKnobSize() == 150);
    // A point of the interface is left between the knob and the edge
    CHECK(layout.getKnobTravel() == 95);
    const StickMotion::Point pull = layout.getPull(215 - 95, 865 + 2 * 95);
    CHECK(pull.x == doctest::Approx(-1));
    CHECK(pull.y == doctest::Approx(2));

    Style style = withStick();
    style.isJumpSwapped = true;
    check(layOut(Usual, style), {{Sneak, 1760, 740, 120}, {Jump, 1760, 870, 120}});
    style = withStick();
    style.isLeftHanded = true;
    style.size = 1;
    layout = layOut(Usual, style);
    CHECK(name(layout.getWalkArea()) == "1490,650 390x390");
    check(layout, {{Jump, 40, 695, 144}, {Sneak, 40, 851, 144}});
}

TEST_CASE("The knob of the stick is never cut by the window") {
    for (const Phone& phone : {Usual, Long, Tablet, Old}) {
        for (const int size : {-1, 0, 1}) {
            CAPTURE(phone.width);
            CAPTURE(size);
            Style style = withStick();
            style.size = size;
            const TouchControlsLayout layout = layOut(phone, style);
            const IntRectangle& area = layout.getWalkArea();

            // The finger is at the very edge of the window, on the left and then in the corner
            for (const int y : {area.y + area.h / 2, phone.height - 1}) {
                StickMotion stick;
                stick.pull(layout.getPull(0, y), layout.getFarthestPull());
                for (int i = 0; i < 60; ++i)
                    stick.update(1 / 60.f);
                const float travel = (float)layout.getKnobTravel(), knob = (float)layout.getKnobSize() / 2;
                const float left = (float)area.x + (float)area.w / 2 + stick.getKnob().x * travel - knob;
                const float bottom = (float)area.y + (float)area.h / 2 + stick.getKnob().y * travel + knob;
                CHECK(left > -0.5f);
                CHECK(bottom < (float)phone.height + 0.5f);
            }
        }
    }
}

TEST_CASE("The hotbar gets shorter next to large controls") {
    const auto slots = [](const Phone& phone, WalkControl walk, int sizeOption) {
        std::array<int, 3> result{};
        for (int size = -1; size <= 1; ++size) {
            Style style;
            style.walk = walk;
            style.size = size;
            result[size + 1] = layOut(phone, style, sizeOption).countSlots(phone.pixelsPerMillimeter);
        }
        return result;
    };
    using Slots = std::array<int, 3>;
    for (const WalkControl walk : {WalkControl::Cross, WalkControl::Stick}) {
        CHECK(slots(Usual, walk, -1) == Slots{7, 7, 7});
        CHECK(slots(Usual, walk, 0) == Slots{6, 6, 6});
        CHECK(slots(Usual, walk, 1) == Slots{6, 6, 6});
        for (int sizeOption = -1; sizeOption <= 1; ++sizeOption) {
            CHECK(slots(Long, walk, sizeOption) == Slots{8, 8, 8});
            CHECK(slots(Tablet, walk, sizeOption) == Slots{8, 8, 8});
        }
        CHECK(slots(Old, walk, -1) == Slots{8, 8, 8});
    }
    CHECK(slots(Old, WalkControl::Cross, 0) == Slots{7, 6, 5});
    CHECK(slots(Old, WalkControl::Stick, 0) == Slots{6, 5, 4});
}

TEST_CASE("The controls fit every screen and cover nothing") {
    const std::vector<TouchButton> ground = {Up, Left, Right, Down, UpLeft, UpRight, Jump, Sneak, Pause, Chat};
    const std::vector<TouchButton> flight = {Up,   Left, Right,      Down,  UpLeft, UpRight,
                                             Rise, Fall, StopFlying, Pause, Chat};
    for (int width = 480; width <= 3200; width += 80) {
        for (int height = 320; height <= (std::min)(width, 1600); height += 40) {
            for (int variant = 0; variant < 3 * 3 * 8; ++variant) {
                const Phone phone = {width, height, static_cast<float>(height) / 68};
                const int sizeOption = variant % 3 - 1;
                Style style;
                style.size = variant / 3 % 3 - 1;
                style.walk = variant / 9 % 2 ? WalkControl::Stick : WalkControl::Cross;
                style.isLeftHanded = variant / 18 % 2;
                style.isJumpSwapped = variant / 36 % 2;
                const TouchControlsLayout layout = layOut(phone, style, sizeOption);
                const IntRectangle bar = HotbarLayout::place(
                    width, height, getScale(phone, sizeOption), layout.countSlots(phone.pixelsPerMillimeter)
                );
                const auto fail = [&](const std::string& what) {
                    FAIL(what << " at " << width << "x" << height << ", variant " << variant);
                };

                for (const std::vector<TouchButton>& shown : {ground, flight}) {
                    std::vector<IntRectangle> parts = {bar};
                    if (style.walk == WalkControl::Stick) parts.push_back(layout.getWalkArea());
                    for (const TouchButton button : shown)
                        if (layout.get(button).w > 0) parts.push_back(layout.get(button));
                    for (std::size_t i = 0; i < parts.size(); ++i) {
                        const IntRectangle& part = parts[i];
                        if (part.x < 0 || part.y < 0 || part.right() > width || part.bottom() > height)
                            fail(name(part) + " is outside");
                        // The square around a stick is as low as the bar, the circle is not
                        for (std::size_t j = 0; j < i; ++j)
                            if (overlap(part, parts[j]) && !(j == 0 && i == 1 && style.walk == WalkControl::Stick))
                                fail(name(part) + " covers " + name(parts[j]));
                    }
                }
            }
        }
    }
}

TEST_CASE("The arrows walk, and the corners come only after the way forward") {
    Thumbs thumbs;
    CHECK(thumbs.controls.getLook(UpLeft) == TouchControls::Look::Hidden);
    thumbs.press(1, UpLeft);
    CHECK(thumbs.controls.getForward() * thumbs.controls.getLeft() == 0);
    thumbs.lift(1);

    thumbs.press(1, Up);
    CHECK(thumbs.controls.getForward() == 1);
    CHECK(thumbs.controls.getLook(Up) == TouchControls::Look::Down);
    CHECK(thumbs.controls.getLook(Left) == TouchControls::Look::Faint);
    thumbs.slide(1, UpLeft);
    CHECK(thumbs.controls.getForward() == 1);
    CHECK(thumbs.controls.getLeft() == 1);
    thumbs.slide(1, UpRight);
    CHECK(thumbs.controls.getLeft() == -1);
    thumbs.slide(1, Down);
    CHECK(thumbs.controls.getForward() == -1);
    CHECK(thumbs.controls.getLook(UpLeft) == TouchControls::Look::Hidden);

    // Off the cross the thumb still holds the nearest arrow
    thumbs.slide(1, thumbs.getX(Right) + 300, thumbs.getY(Right));
    CHECK(thumbs.controls.getLeft() == -1);
    thumbs.lift(1);
    thumbs.update();
    CHECK(thumbs.controls.getLeft() == 0);
}

TEST_CASE("A finger works only where it was put down") {
    Thumbs thumbs;
    CHECK(thumbs.controls.isAt(thumbs.getX(Jump), thumbs.getY(Jump)));
    CHECK_FALSE(thumbs.controls.isAt(960, 400));
    thumbs.press(1, 960, 400);
    for (const TouchButton button : {Up, Sneak, Jump, Pause}) {
        thumbs.slide(1, button);
        CHECK(thumbs.controls.getLook(button) == TouchControls::Look::Up);
    }
    CHECK(thumbs.controls.getForward() == 0);
    thumbs.lift(1);
    CHECK_FALSE(thumbs.controls.isClicked(Pause));
}

TEST_CASE("Sneaking is switched by a touch that begins on its button") {
    Thumbs thumbs;
    thumbs.tap(Sneak);
    CHECK(thumbs.controls.isSneaking());
    CHECK(thumbs.controls.getLook(Sneak) == TouchControls::Look::On);

    thumbs.press(1, Up);
    thumbs.slide(1, Sneak);
    CHECK(thumbs.controls.isSneaking());
    // The thumb rests in the middle and the player walks on
    CHECK(thumbs.controls.getForward() == 1);
    thumbs.lift(1);

    // Another window or a screen over the game do not change it
    thumbs.controls.setLayout(layOut(Long));
    CHECK(thumbs.controls.isSneaking());
    thumbs.tap(Sneak);
    CHECK_FALSE(thumbs.controls.isSneaking());
}

TEST_CASE("The jump in the middle of the cross") {
    Thumbs thumbs(withJumpInTheMiddle());
    thumbs.press(1, Jump);
    thumbs.update();
    CHECK(thumbs.controls.isJumping());
    thumbs.lift(1);

    thumbs.press(1, Up);
    CHECK_FALSE(thumbs.controls.isJumping());
    for (int i = 0; i < 2; ++i) {
        // One jump each time, and the player walks on
        thumbs.slide(1, Jump);
        CHECK(thumbs.controls.isJumping());
        CHECK(thumbs.controls.getForward() == 1);
        thumbs.update();
        CHECK_FALSE(thumbs.controls.isJumping());
        CHECK(thumbs.controls.getForward() == 1);
        thumbs.slide(1, Up);
    }
}

TEST_CASE("Flight on the touch controls") {
    Thumbs thumbs;
    thumbs.tap(Sneak);
    thumbs.press(1, Jump);
    CHECK(thumbs.controls.isJumping());
    CHECK(thumbs.controls.getLook(Rise) == TouchControls::Look::Hidden);

    // The thumb is still on the jump, and that is the rise now
    thumbs.isFlying = true;
    thumbs.update();
    CHECK_FALSE(thumbs.controls.isSneaking());
    CHECK_FALSE(thumbs.controls.isJumping());
    CHECK(thumbs.controls.isRising());
    thumbs.slide(1, Fall);
    CHECK_FALSE(thumbs.controls.isRising());
    CHECK(thumbs.controls.isFalling());

    // Not by sliding over the wing
    thumbs.slide(1, StopFlying);
    CHECK_FALSE(thumbs.controls.isClicked(StopFlying));
    thumbs.lift(1);
    thumbs.tap(StopFlying);
    CHECK(thumbs.controls.isClicked(StopFlying));
    thumbs.isFlying = false;
    thumbs.update();
    CHECK_FALSE(thumbs.controls.isClicked(StopFlying));
    CHECK(thumbs.controls.getLook(StopFlying) == TouchControls::Look::Hidden);
}

TEST_CASE("The way forward in water leads up, but not in flight") {
    for (const Style& style : {Style(), withStick()}) {
        Thumbs thumbs(style);
        const IntRectangle& area = thumbs.controls.getLayout().getWalkArea();
        thumbs.press(1, area.x + area.w / 2, area.y + 1);
        CHECK(thumbs.controls.getForward() == doctest::Approx(1).epsilon(0.01));
        CHECK_FALSE(thumbs.controls.isJumping());
        thumbs.isInWater = true;
        thumbs.update();
        CHECK(thumbs.controls.isJumping());
        thumbs.isFlying = true;
        thumbs.update();
        CHECK_FALSE(thumbs.controls.isJumping());
    }
}

TEST_CASE("The pause and the chat open when the finger is lifted over them") {
    Thumbs thumbs;
    thumbs.press(1, Pause);
    CHECK(thumbs.controls.getLook(Pause) == TouchControls::Look::Down);
    CHECK_FALSE(thumbs.controls.isClicked(Pause));
    thumbs.lift(1);
    CHECK(thumbs.controls.isClicked(Pause));
    thumbs.update();
    CHECK_FALSE(thumbs.controls.isClicked(Pause));

    thumbs.press(1, Pause);
    thumbs.slide(1, Chat);
    thumbs.lift(1);
    CHECK_FALSE(thumbs.controls.isClicked(Pause));
    CHECK_FALSE(thumbs.controls.isClicked(Chat));
    thumbs.tap(Chat);
    CHECK(thumbs.controls.isClicked(Chat));
}

TEST_CASE("The stick gives every speed and direction") {
    Thumbs thumbs(withStick());
    const TouchControlsLayout& layout = thumbs.controls.getLayout();
    const int x = layout.getWalkArea().x + layout.getWalkArea().w / 2;
    const int y = layout.getWalkArea().y + layout.getWalkArea().h / 2;
    const int travel = layout.getKnobTravel();

    thumbs.press(1, x + travel / 10, y);
    CHECK(thumbs.controls.getLeft() == 0);
    thumbs.slide(1, x + travel / 2, y);
    CHECK(thumbs.controls.getLeft() == doctest::Approx(-0.5).epsilon(0.03));
    CHECK(thumbs.controls.getForward() == 0);

    // Far away from the circle the player walks at full speed, and the finger does not turn the camera
    thumbs.slide(1, x + 3000, y - 3000);
    CHECK_FALSE(thumbs.controls.isAt(x + 3000, y - 3000));
    CHECK(thumbs.controls.isHeldBy(1));
    CHECK(thumbs.controls.getForward() == doctest::Approx(0.7071).epsilon(0.001));
    CHECK(thumbs.controls.getLeft() == doctest::Approx(-0.7071).epsilon(0.001));
    CHECK(thumbs.controls.getStickFinger() == 1);
    thumbs.lift(1);
    thumbs.update();
    CHECK_FALSE(thumbs.controls.isHeldBy(1));
    CHECK(thumbs.controls.getForward() == 0);
    CHECK_FALSE(thumbs.controls.getStickFinger());
}
