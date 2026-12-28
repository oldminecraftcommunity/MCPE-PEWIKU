#include "TouchControlsLayout.h"

#include <algorithm>
#include <cmath>

#include "HotbarLayout.h"

namespace {

// In points of the interface, by the size option. A larger circle would touch a hotbar of eight slots
struct StickSize {
    int circle, knob;
};
constexpr StickSize Sticks[] = {{58, 24}, {70, 30}, {78, 38}};

const StickSize& getStick(const TouchControlsLayout::Style& style) {
    return Sticks[style.size + 1];
}

} // namespace

TouchControlsLayout::TouchControlsLayout(int width, int height, GuiScale scale, int step, const Style& style)
    : width(width),
      scale(scale),
      style(style),
      unit((std::max)(1, scale.value + style.size * step)),
      smallUnit((std::max)(1, (std::max)(unit, scale.value) - step)) {
    buttons.fill(IntRectangle(0, 0, 0, 0));
    const bool isCross = style.walk == WalkControl::Cross;
    const int size = ButtonSize * unit, gap = Gap * unit, next = size + gap;
    const int edge = Edge * scale.value, bottom = height - edge;

    const int walkSize = isCross ? 3 * size + 2 * gap : getStick(style).circle * scale.value;
    const int walkX = style.isLeftHanded ? width - edge - walkSize : edge;
    const int sideX = style.isLeftHanded ? edge : width - edge - size;
    walkArea = IntRectangle(walkX, bottom - walkSize, walkSize, walkSize);

    // One button is level with the middle of the cross, two stand on both sides of the middle of a stick. On a tiny
    // screen two large ones are higher than the stick
    const int middle = bottom - walkSize / 2;
    const int sideY = isCross ? middle - size / 2 : (std::min)(middle - gap / 2, bottom - next) - size;
    const TouchButton aside = style.isJumpSwapped ? TouchButton::Sneak : TouchButton::Jump;
    const TouchButton other = style.isJumpSwapped ? TouchButton::Jump : TouchButton::Sneak;
    place(aside, sideX, sideY, size);
    if (isCross) {
        const auto putInCross = [&](TouchButton button, int column, int row) {
            place(button, walkArea.x + column * next, walkArea.y + row * next, size);
        };
        putInCross(TouchButton::UpLeft, 0, 0);
        putInCross(TouchButton::Up, 1, 0);
        putInCross(TouchButton::UpRight, 2, 0);
        putInCross(TouchButton::Left, 0, 1);
        putInCross(other, 1, 1);
        putInCross(TouchButton::Right, 2, 1);
        putInCross(TouchButton::Down, 1, 2);
    } else {
        place(other, sideX, sideY + next, size);
    }

    // After the take-off the thumb is already on the rise
    place(TouchButton::Rise, sideX, sideY, size);
    place(TouchButton::Fall, sideX, sideY + next, size);
    const int smallSize = ButtonSize * smallUnit;
    place(TouchButton::StopFlying, sideX + (size - smallSize) / 2, sideY - 6 * unit - smallSize, smallSize);

    const int corner = CornerButtonSize * scale.value, cornerEdge = CornerEdge * scale.value;
    place(TouchButton::Pause, width - cornerEdge - corner, cornerEdge, corner);
    place(TouchButton::Chat, width - cornerEdge - 2 * corner - Gap * scale.value, cornerEdge, corner);
}

void TouchControlsLayout::place(TouchButton button, int x, int y, int size) {
    buttons[static_cast<std::size_t>(button)] = IntRectangle(x, y, size, size);
}

int TouchControlsLayout::getUnit(TouchButton button) const {
    if (button == TouchButton::Pause || button == TouchButton::Chat) return scale.value;
    return button == TouchButton::StopFlying ? smallUnit : unit;
}

int TouchControlsLayout::getKnobSize() const {
    return getStick(style).knob * scale.value;
}

int TouchControlsLayout::getKnobTravel() const {
    return ((getStick(style).circle - getStick(style).knob) / 2 - 1) * scale.value;
}

StickMotion::Point TouchControlsLayout::getPull(int x, int y) const {
    const auto getShare = [&](int place, int start, int size) {
        return (static_cast<float>(place - start) - static_cast<float>(size) / 2) / static_cast<float>(getKnobTravel());
    };
    return {getShare(x, walkArea.x, walkArea.w), getShare(y, walkArea.y, walkArea.h)};
}

float TouchControlsLayout::getFarthestPull() const {
    return static_cast<float>(walkArea.w) / 2 / static_cast<float>(getKnobTravel());
}

float TouchControlsLayout::getWalkEdgeAtHotbar() const {
    const auto edge = static_cast<float>(Edge * scale.value);
    // Only the lower arrow is as low as the bar
    if (style.walk == WalkControl::Cross) return edge + static_cast<float>((2 * ButtonSize + Gap) * unit);

    const float radius = static_cast<float>(walkArea.w) / 2;
    const float barTop = static_cast<float>((HotbarLayout::Height + 1 - Edge) * scale.value);
    const float up = (std::max)(0.f, radius - barTop);
    return edge + radius + std::sqrt(radius * radius - up * up);
}

int TouchControlsLayout::countSlots(float pixelsPerMillimeter) const {
    constexpr int Least = 3, Usual = 6, Most = 8;
    // The thumbs need this much of the width
    constexpr float FreeMillimeters = 80;
    const auto getFree = [&](int slots) { return width - HotbarLayout::SlotStep * slots * scale.value; };

    int slots = Usual;
    while (slots < Most && static_cast<float>(getFree(slots)) / pixelsPerMillimeter >= FreeMillimeters)
        ++slots;
    const float edge = getWalkEdgeAtHotbar() + static_cast<float>(2 * scale.value);
    while (slots > Least && static_cast<float>(getFree(slots) - 4 * scale.value) / 2 < edge)
        --slots;
    return slots;
}
