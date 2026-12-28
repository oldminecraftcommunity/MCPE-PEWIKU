#pragma once

// Where a press goes that has moved this far
enum class DragDirection { Unclear, Sideways, UpOrDown };
DragDirection getDragDirection(float dx, float dy);

// The position of content in an area. The content follows the pointer, flies on after a flick, slows down and springs
// back when it was pulled over an end. Content that fits gives way to the pointer too, and always comes back.
class DragScroll
{
public:
    DragScroll() : DragScroll(0, 0) {}
    DragScroll(int areaHeight, int contentHeight);

    // The same content after its size has changed
    void resize(int areaHeight, int contentHeight);

    // True when the press has stopped flying content: it is not for what lies under the pointer
    bool press(float y, double timeMs);
    // True when the press has moved the content
    bool release(float y, double timeMs);
    // Every frame, with the place of the pointer
    void update(float y, double timeMs);
    void scrollBy(float pixels);
    void moveToEnd();

    float getOffset() const { return offset; }   // the height above the area
    bool canScroll() const { return limit > 0; } // the content is higher than the area
    bool isAtEnd() const { return offset >= limit; }
    bool isPressed() const { return pressed; }
    bool isDragged() const { return dragged; }
    // Of the scroll bar: 1 while the content moves, then slowly down to 0
    float getBrightness() const;

private:
    void drag(float y, double timeMs);
    void fly(float elapsedMs);
    float getFlightEnd() const;
    void fade(double timeMs);
    float clamp(float value) const;

    float limit; // the largest offset
    float offset = 0;

    bool pressed = false;
    bool dragged = false;
    float pressY = 0, pressOffset = 0, lastY = 0;
    double pressTime = 0, lastDragTime = 0;

    bool flying = false;
    double releaseTime = 0;
    float releaseOffset = 0, speed = 0; // interface pixels per millisecond
    float edge = 0, edgeTime = 0;       // elapsed time when the content reaches the edge, negative if it stops short

    bool wheeled = false; // since the last frame
    float brightness = 0; // goes evenly
    double frameTime = 0, movedTime = -1e9;
};
