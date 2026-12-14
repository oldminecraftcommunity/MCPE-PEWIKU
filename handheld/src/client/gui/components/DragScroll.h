#pragma once

#include <cstdint>

// The position of content that is higher than its area. The content follows the pointer, flies on after a flick,
// slows down and springs back when it was pulled over an end.
class DragScroll {
public:
	DragScroll() : DragScroll(0, 0) {}
	DragScroll(int areaHeight, int contentHeight);

	// The same content after its size has changed
	void resize(int areaHeight, int contentHeight);

	void press(float y, int64_t timeMs);
	void drag(float y, int64_t timeMs);
	void release(int64_t timeMs);
	// Moves the content that nobody holds
	void update(int64_t timeMs);
	void scrollBy(float pixels);

	// For the brightness of the scroll bar, 20 times a second
	void tick();

	float getOffset() const { return offset; } // the height above the area
	bool canScroll() const { return limit > 0; }
	bool isPressed() const { return pressed; }
	bool isDragged() const { return dragged; }
	float getBrightness() const { return brightness; }

private:
	void step();
	float clamp(float value) const;

	float limit; // the largest offset
	float offset = 0;

	bool pressed = false;
	bool dragged = false;
	float pressY = 0, pressOffset = 0;
	int64_t pressTime = 0, lastDragTime = 0;

	bool flying = false;
	float speed = 0; // in pixels for a step
	int64_t lastStepTime = 0;

	float brightness = 0;
	int brightTicks = 0; // after the wheel
};
