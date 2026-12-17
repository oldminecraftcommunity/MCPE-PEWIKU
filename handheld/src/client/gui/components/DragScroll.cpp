#include "DragScroll.h"
#include <cmath>

static const float DragThreshold = 5;
static const int StepMs = 16;
static const int FlickMs = 100; // a pointer that rested longer before the release does not throw the content
static const float MinFlickSpeed = 1 / 3.0f, MinSpeed = 0.01f;
static const float Friction = 0.95f;
// Parts of the distance behind an end: how the content stops there and how it comes back
static const float EndBraking = 0.03f, EndReturn = 0.08f;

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

void DragScroll::press(float y, int64_t timeMs) {
	pressed = true;
	dragged = flying = false;
	offset = clamp(offset);
	pressY = lastY = y;
	pressOffset = offset;
	pressTime = lastDragTime = timeMs;
}

void DragScroll::drag(float y, int64_t timeMs) {
	if (!dragged) {
		if (std::abs(y - pressY) < DragThreshold) return;
		// Keep the part of the movement past the threshold, even on a long frame.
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

bool DragScroll::release(float y, int64_t timeMs) {
	if (!pressed) return false;
	// A click inside one frame has not been seen by update
	if (y != lastY) drag(y, timeMs);
	const bool wasDragged = dragged, isFlick = dragged && timeMs - lastDragTime <= FlickMs;
	pressed = dragged = false;
	const float steps = (timeMs - pressTime) / (float)StepMs;
	speed = isFlick ? (offset - pressOffset) / (steps > 1 ? steps : 1) : 0;
	flying = std::abs(speed) > MinFlickSpeed || offset != clamp(offset);
	lastStepTime = timeMs;
	return wasDragged;
}

void DragScroll::update(float y, int64_t timeMs) {
	if (pressed) drag(y, timeMs);
	for (; flying && timeMs - lastStepTime >= StepMs; lastStepTime += StepMs) step();
}

void DragScroll::step() {
	offset += speed;
	speed *= Friction;
	const float back = clamp(offset) - offset;
	if (back != 0) speed = back * speed <= 0 ? speed + back * EndBraking : back * EndReturn;
	if (std::abs(speed) > MinSpeed) return;
	flying = false;
	offset = clamp(offset);
}

void DragScroll::scrollBy(float pixels) {
	flying = false;
	offset = clamp(offset + pixels);
	brightTicks = 8;
}

void DragScroll::tick() {
	const bool isBright = dragged || flying || brightTicks > 0;
	if (brightTicks > 0) --brightTicks;
	brightness += isBright ? 0.33f : -0.1f;
	brightness = brightness < 0 ? 0 : brightness > 1 ? 1 : brightness;
}
