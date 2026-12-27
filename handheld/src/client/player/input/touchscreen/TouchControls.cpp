#include "TouchControls.h"

#include <algorithm>
#include <cmath>
#include <cstdlib>
#include <iterator>

namespace {

constexpr TouchButton SideButtons[] = {
    TouchButton::Jump, TouchButton::Sneak, TouchButton::Rise, TouchButton::Fall, TouchButton::StopFlying
};
constexpr TouchButton CornerButtons[] = {TouchButton::Pause, TouchButton::Chat};
// Those that are held for a while. A thumb may slide from one to another
constexpr TouchButton LongButtons[] = {TouchButton::Jump, TouchButton::Rise, TouchButton::Fall};

// A thumb never lies in the very middle of the stick
constexpr float DeadZone = 0.2f;

} // namespace

void TouchControls::setLayout(const TouchControlsLayout& newLayout) {
    layout = newLayout;
    release();
}

void TouchControls::release() {
    holds.clear();
    held.reset();
    clicked.reset();
    left = forward = 0;
    knobRight = knobDown = 0;
    jumping = isForward = false;
}

bool TouchControls::isShown(TouchButton button) const {
    switch (button) {
    case Up:
    case Left:
    case Right:
    case Down: return isCross();
    case UpLeft:
    case UpRight: return isCross() && isForward;
    case Jump:
    case Sneak: return !isFlying;
    case Rise:
    case Fall:
    case StopFlying: return isFlying;
    case Pause:
    case Chat: return true;
    }
    return false;
}

std::optional<TouchButton> TouchControls::find(std::span<const TouchButton> buttons, int x, int y) const {
    for (const TouchButton button : buttons) {
        // No finger gets lost between two buttons
        const int margin = TouchControlsLayout::Gap * layout.getUnit(button) / 2;
        if (isShown(button) && layout.get(button).inset(-margin).contains(x, y)) return button;
    }
    return std::nullopt;
}

bool TouchControls::isAt(int x, int y) const {
    return layout.getWalkArea().contains(x, y) || find(SideButtons, x, y) || find(CornerButtons, x, y);
}

bool TouchControls::isHeldBy(int finger) const {
    return std::any_of(holds.begin(), holds.end(), [&](const Hold& hold) { return hold.id == finger; });
}

std::optional<TouchButton> TouchControls::getMiddle() const {
    if (isFlying) return std::nullopt;
    return layout.getStyle().isJumpSwapped ? Jump : Sneak;
}

std::optional<TouchButton> TouchControls::findInCross(int x, int y) const {
    const IntRectangle& area = layout.getWalkArea();
    // A thumb that has slipped off the cross still holds the nearest button
    const int column = std::clamp((x - area.x) * 3 / area.w, 0, 2);
    const int row = std::clamp((y - area.y) * 3 / area.h, 0, 2);
    if (column == 1 && row == 1) return getMiddle();
    if (row == 0 && isShown(UpLeft) && column != 1) return column == 0 ? UpLeft : UpRight;

    const bool isAcross = std::abs(2 * (x - area.x) - area.w) > std::abs(2 * (y - area.y) - area.h);
    if (row == 1 || (column != 1 && isAcross)) return column == 0 ? Left : Right;
    return row == 0 ? Up : Down;
}

void TouchControls::press(TouchButton button) {
    if (button == Sneak) sneaking = !sneaking;
    if (button == StopFlying) clicked.set(static_cast<std::size_t>(button));
}

std::optional<TouchControls::Hold> TouchControls::begin(const Finger& finger) {
    if (layout.getWalkArea().contains(finger.x, finger.y)) {
        const std::optional<TouchButton> button = isCross() ? findInCross(finger.x, finger.y) : std::nullopt;
        if (button) press(*button);
        return Hold{finger.id, Place::Walk, Up, false, false};
    }
    if (const std::optional<TouchButton> button = find(SideButtons, finger.x, finger.y)) {
        press(*button);
        return Hold{finger.id, Place::Side, *button, false, false};
    }
    if (const std::optional<TouchButton> button = find(CornerButtons, finger.x, finger.y))
        return Hold{finger.id, Place::Corner, *button, false, false};
    return std::nullopt;
}

void TouchControls::update(std::span<const Finger> fingers, bool isPlayerFlying, bool isInWater) {
    if (isPlayerFlying && !isFlying) sneaking = false;
    isFlying = isPlayerFlying;
    left = forward = 0;
    knobRight = knobDown = 0;
    jumping = false;
    held.reset();
    clicked.reset();

    std::erase_if(holds, [&](const Hold& hold) {
        return std::none_of(fingers.begin(), fingers.end(), [&](const Finger& finger) { return finger.id == hold.id; });
    });
    for (const Finger& finger : fingers) {
        const auto isFinger = [&](const Hold& hold) { return hold.id == finger.id; };
        if (finger.isPressed) {
            std::erase_if(holds, isFinger);
            if (const std::optional<Hold> hold = begin(finger)) holds.push_back(*hold);
        }
        const auto hold = std::find_if(holds.begin(), holds.end(), isFinger);
        if (hold == holds.end()) continue;

        switch (hold->place) {
        case Place::Walk:
            if (isCross())
                walkByCross(*hold, finger);
            else
                walkByStick(finger);
            break;
        case Place::Side: holdAtSide(*hold, finger); break;
        case Place::Corner: holdInCorner(*hold, finger); break;
        }
        if (!finger.isDown) holds.erase(hold);
    }
    isForward = isHeld(Up) || isHeld(UpLeft) || isHeld(UpRight);
    // Swims up. In flight there is a button for that
    if (isInWater && !isFlying && (isForward || forward > 0.5f)) jumping = true;
    left = std::clamp(left, -1.f, 1.f);
    forward = std::clamp(forward, -1.f, 1.f);
}

void TouchControls::walkByCross(Hold& hold, const Finger& finger) {
    std::optional<TouchButton> button = findInCross(finger.x, finger.y);
    if (button == getMiddle()) {
        if (button && !hold.hasWalked) {
            setHeld(*button);
            jumping |= button == Jump;
        }
        if (!hold.hasWalked || !isForward) return;
        // From the arrow to the jump: one jump, and the player walks on
        jumping |= button == Jump && !hold.hasJumped;
        hold.hasJumped = true;
        button = Up;
    } else {
        hold.hasWalked = true;
        hold.hasJumped = false;
    }

    setHeld(*button);
    if (button == Up || button == UpLeft || button == UpRight) forward += 1;
    if (button == Down) forward -= 1;
    if (button == Left || button == UpLeft) left += 1;
    if (button == Right || button == UpRight) left -= 1;
}

void TouchControls::walkByStick(const Finger& finger) {
    const IntRectangle& area = layout.getWalkArea();
    const auto travel = static_cast<float>(layout.getKnobTravel());
    float right = (static_cast<float>(finger.x - area.x) - static_cast<float>(area.w) / 2) / travel;
    float down = (static_cast<float>(finger.y - area.y) - static_cast<float>(area.h) / 2) / travel;
    const float length = std::hypot(right, down);
    if (length > 1) {
        right /= length;
        down /= length;
    }
    knobRight = right;
    knobDown = down;
    if (length < DeadZone) return;
    left -= right;
    forward -= down;
}

void TouchControls::holdAtSide(Hold& hold, const Finger& finger) {
    const bool isLong = std::find(std::begin(LongButtons), std::end(LongButtons), hold.button) != std::end(LongButtons);
    if (isLong) {
        std::optional<TouchButton> nearest = find(LongButtons, finger.x, finger.y);
        // A thumb is not exact, and the jump turns into the rise under it
        for (const TouchButton button : LongButtons) {
            const IntRectangle& area = layout.get(button);
            if (!nearest && isShown(button) && area.inset(-area.w / 2).contains(finger.x, finger.y)) nearest = button;
        }
        if (!nearest) return;
        hold.button = *nearest;
        jumping |= hold.button == Jump;
        setHeld(hold.button);
    } else if (find({&hold.button, 1}, finger.x, finger.y)) {
        setHeld(hold.button);
    }
}

void TouchControls::holdInCorner(const Hold& hold, const Finger& finger) {
    if (!find({&hold.button, 1}, finger.x, finger.y)) return;
    if (finger.isDown)
        setHeld(hold.button);
    else
        clicked.set(static_cast<std::size_t>(hold.button));
}

TouchControls::Look TouchControls::getLook(TouchButton button) const {
    if (!isShown(button)) return Look::Hidden;
    if (button == Sneak && sneaking) return Look::On;
    if (isHeld(button)) return Look::Down;
    const bool isAside = button == Left || button == Right || button == Down;
    return isForward && isAside ? Look::Faint : Look::Up;
}
