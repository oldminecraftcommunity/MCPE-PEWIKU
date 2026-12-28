#pragma once

// How the knob of the touch stick looks while a thumb moves it. The player walks by the exact place of the thumb; the
// knob goes after it as if through something thick, over the edge of the circle, and springs back when it is let go.
class StickMotion
{
public:
    // In shares of the way from the middle of the circle to its edge, right and down
    struct Point {
        float x = 0, y = 0;
    };

    /// @param farthest The knob comes closer and closer to this place, however far the thumb is. More than 1
    void pull(Point thumb, float farthest);
    void letGo();
    /// @param seconds Since the last frame
    void update(float seconds);
    /// At once in the middle
    void reset() { *this = {}; }

    Point getKnob() const { return knob.place; }
    /// Goes after the knob
    Point getShade() const { return shade.place; }

private:
    struct Spring {
        Point place, speed;
        void update(Point target, float frequency, float damping, float seconds);
    };

    Point target;
    bool isPulled = false;
    Spring knob, shade;
};
