#pragma once
#include "ControlState.h"
#include <memory>

class Minecraft;
class NinePatchLayer;
struct IntRectangle;

// The stretched skin shared by text and image buttons
class ButtonBackground {
public:
	// A disabled button must not look like an empty text box
	static int getTextColor(ControlState state);

	void init(Minecraft*, const IntRectangle& normal, const IntRectangle& pressed);
	void draw(ControlState state, int x, int y, int width, int height);
	bool initialized() const { return normal != nullptr; }
private:
	std::shared_ptr<NinePatchLayer> normal, pressed;
};
