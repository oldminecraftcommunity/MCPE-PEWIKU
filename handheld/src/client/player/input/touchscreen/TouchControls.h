#pragma once

#include <bitset>
#include <optional>
#include <span>
#include <vector>

#include "../../../gui/hud/TouchControlsLayout.h"

// What the fingers on the controls of a touch screen want from the player, and how the buttons look meanwhile
class TouchControls
{
public:
    struct Finger {
        int id;
        int x, y;
        // Since the last update. A quick tap is pressed and not down any more
        bool isPressed, isDown;
    };

    // Faint: for a direction that is far from the thumb while the player walks forward. On: sneaking is switched on
    enum class Look { Hidden, Faint, Up, Down, On };

    explicit TouchControls(const TouchControlsLayout& layout) : layout(layout) {}

    const TouchControlsLayout& getLayout() const { return layout; }
    /// For another window or other options. The fingers have to be put down again
    void setLayout(const TouchControlsLayout& newLayout);
    void release();

    /// Whether a finger that is put there is for the controls and not for the camera
    bool isAt(int x, int y) const;
    /// Whether the finger was put down on the controls. It may be anywhere by now
    bool isHeldBy(int finger) const;
    /// @param fingers Those that are down or were down since the last update
    void update(std::span<const Finger> fingers, bool isPlayerFlying, bool isInWater);

    // From -1 to 1. A stick gives the values between them too
    float getLeft() const { return left; }
    float getForward() const { return forward; }
    bool isJumping() const { return jumping; }
    bool isSneaking() const { return sneaking; }
    bool isRising() const { return isHeld(TouchButton::Rise); }
    bool isFalling() const { return isHeld(TouchButton::Fall); }
    /// In the last update. Only for StopFlying, Pause and Chat
    bool isClicked(TouchButton button) const { return clicked.test(static_cast<std::size_t>(button)); }

    Look getLook(TouchButton button) const;
    IntRectangle getKnob() const { return layout.getKnob(knobRight, knobDown); }

private:
    using enum TouchButton;
    using ButtonSet = std::bitset<TouchControlsLayout::Buttons>;

    // A finger belongs to the place where it was put down
    enum class Place { Walk, Side, Corner };
    struct Hold {
        int id;
        Place place;
        // At the side and in the corner
        TouchButton button;
        // In the cross: was on an arrow
        bool hasWalked;
        // In the cross: came to the jump from an arrow and has jumped
        bool hasJumped;
    };

    bool isCross() const { return layout.getStyle().walk == WalkControl::Cross; }
    bool isShown(TouchButton button) const;
    bool isHeld(TouchButton button) const { return held.test(static_cast<std::size_t>(button)); }
    void setHeld(TouchButton button) { held.set(static_cast<std::size_t>(button)); }
    std::optional<TouchButton> find(std::span<const TouchButton> buttons, int x, int y) const;
    // Nothing is in the middle of the cross in flight
    std::optional<TouchButton> getMiddle() const;
    std::optional<TouchButton> findInCross(int x, int y) const;

    std::optional<Hold> begin(const Finger& finger);
    void press(TouchButton button);
    void walkByCross(Hold& hold, const Finger& finger);
    void walkByStick(const Finger& finger);
    void holdAtSide(Hold& hold, const Finger& finger);
    void holdInCorner(const Hold& hold, const Finger& finger);

    TouchControlsLayout layout;
    std::vector<Hold> holds;
    bool isFlying = false;
    // In the last update
    bool isForward = false;

    float left = 0, forward = 0;
    float knobRight = 0, knobDown = 0;
    bool jumping = false, sneaking = false;
    ButtonSet held, clicked;
};
