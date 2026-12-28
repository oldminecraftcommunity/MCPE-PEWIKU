#include "DragScroll.h"
#include <cmath>

constexpr float DragThreshold = 5; // a shorter way does not count as a movement
constexpr int FlickMs = 100;       // a pointer that rested longer before the release does not throw the content
// A thrown content slows down e times in CoastMs and passes speed * CoastMs in all. The spring back to an end
// takes SpringMs for the same.
constexpr float CoastMs = 300, SpringMs = 50;
constexpr float MinFlickSpeed = 0.02f; // pixels of the interface for a millisecond
// The scroll bar stays bright for BrightMs after the last movement
constexpr float LightUpMs = 100, BrightMs = 500, FadeMs = 1200;

DragDirection getDragDirection(float dx, float dy) {
    dx = std::abs(dx);
    dy = std::abs(dy);
    if (dx < DragThreshold && dy < DragThreshold) return DragDirection::Unclear;
    return dx > dy ? DragDirection::Sideways : DragDirection::UpOrDown;
}

DragScroll::DragScroll(int areaHeight, int contentHeight) {
    resize(areaHeight, contentHeight);
}

void DragScroll::resize(int areaHeight, int contentHeight) {
    limit = contentHeight > areaHeight ? (float)(contentHeight - areaHeight) : 0.0f;
    offset = clamp(offset);
    flying = false;
}

float DragScroll::clamp(float value) const {
    return value < 0 ? 0 : value > limit ? limit : value;
}

bool DragScroll::press(float y, double timeMs) {
    const bool hasStopped = flying && std::abs(getFlightEnd() - offset) >= DragThreshold;
    pressed = true;
    dragged = flying = false;
    offset = clamp(offset);
    pressY = lastY = y;
    pressOffset = offset;
    pressTime = lastDragTime = timeMs;
    return hasStopped;
}

void DragScroll::drag(float y, double timeMs) {
    if (!dragged) {
        if (std::abs(y - pressY) < DragThreshold) return;
        // The movement past the threshold counts too, even when one long frame holds all of it
        dragged = true;
        pressY += y > pressY ? DragThreshold : -DragThreshold;
    }
    if (y == lastY) return;
    lastY = y;
    lastDragTime = timeMs;
    const float wanted = pressOffset - (y - pressY);
    // Behind an end the content moves two times slower
    offset = clamp(wanted) + (wanted - clamp(wanted)) / 2;
}

bool DragScroll::release(float y, double timeMs) {
    if (!pressed) return false;
    // A click inside one frame has not been seen by update
    if (y != lastY) drag(y, timeMs);
    const bool wasDragged = dragged, isFlick = dragged && timeMs - lastDragTime <= FlickMs;
    pressed = dragged = false;
    const float duration = (float)(timeMs - pressTime);
    speed = isFlick ? (offset - pressOffset) / (duration > 16 ? duration : 16) : 0;
    if (std::abs(speed) < MinFlickSpeed) speed = 0;
    releaseOffset = offset;
    releaseTime = timeMs;
    flying = speed != 0 || offset != clamp(offset);

    if (offset != clamp(offset)) {
        edge = clamp(offset);
        edgeTime = 0;
    } else if (speed != 0) {
        edge = speed > 0 ? limit : 0;
        // The time when the glide reaches the end, from the inverse of its exponent; -1 when it stops short
        const float fraction = (edge - offset) / (speed * CoastMs);
        edgeTime = fraction < 1 ? -CoastMs * std::log1p(-fraction) : -1;
    }
    return wasDragged;
}

void DragScroll::update(float y, double timeMs) {
    if (pressed) drag(y, timeMs);
    if (flying) fly((float)(timeMs - releaseTime));
    fade(timeMs);
}

float DragScroll::getFlightEnd() const {
    return edgeTime < 0 ? clamp(releaseOffset + speed * CoastMs) : edge;
}

// Counted from the release: a late frame neither skips a step nor changes the path
void DragScroll::fly(float elapsedMs) {
    if (edgeTime < 0 || elapsedMs < edgeTime) {
        const float travel = -std::expm1(-elapsedMs / CoastMs);
        offset = releaseOffset + speed * CoastMs * travel;
        if (std::abs(speed * CoastMs * (1 - travel)) < 0.01f) {
            offset = getFlightEnd();
            flying = false;
        }
        return;
    }

    // A critically damped spring back to the end, which starts with the speed that the glide had there
    const float t = elapsedMs - edgeTime;
    const float distance = releaseOffset - clamp(releaseOffset);
    const float velocity = speed * std::exp(-edgeTime / CoastMs);
    const float decay = std::exp(-t / SpringMs);
    const float displacement = (distance + (velocity + distance / SpringMs) * t) * decay;
    offset = edge + displacement;
    if (std::abs(displacement) < 0.01f && std::abs(velocity * decay) < 0.001f) {
        offset = edge;
        flying = false;
    }
}

void DragScroll::scrollBy(float pixels) {
    flying = false;
    offset = clamp(offset + pixels);
    wheeled = true;
}

void DragScroll::moveToEnd() {
    flying = false;
    offset = limit;
}

void DragScroll::fade(double timeMs) {
    if (dragged || flying || wheeled) movedTime = timeMs;
    wheeled = false;
    const float passed = (float)(timeMs - frameTime);
    frameTime = timeMs;
    brightness += timeMs - movedTime <= BrightMs ? passed / LightUpMs : -passed / FadeMs;
    brightness = brightness < 0 ? 0 : brightness > 1 ? 1 : brightness;
}

float DragScroll::getBrightness() const {
    return brightness * brightness * (3 - 2 * brightness);
}
