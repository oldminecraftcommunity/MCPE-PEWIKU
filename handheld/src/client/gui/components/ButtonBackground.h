#pragma once
#include <memory>

class Minecraft;
class NinePatchLayer;
struct IntRectangle;

// The stretched skin shared by text and image buttons
class ButtonBackground {
public:
	enum class State { Normal, Hovered, Pressed, Disabled };
	static State getState(bool active, bool down, bool hovered);
	// A disabled button must not look like an empty text box
	static int getTextColor(State state);

	void init(Minecraft*, const IntRectangle& normal, const IntRectangle& pressed);
	void draw(State state, int x, int y, int width, int height);
	bool initialized() const { return normal != nullptr; }
private:
	std::shared_ptr<NinePatchLayer> normal, pressed;
};
