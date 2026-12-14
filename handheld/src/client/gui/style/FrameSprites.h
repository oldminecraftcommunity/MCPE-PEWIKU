#pragma once
#include "../components/buttons/ImageButton.h"

// Frames in gui/spritesheet.png, with a border of one pixel. The sheet repeats some of their edge rows,
// which are not a part of the frame.
namespace FrameSprites {
	const IntRectangle Raised(8, 33, 8, 7); // a button, a plate
	const IntRectangle Sunken(0, 32, 8, 7); // a pressed button, a slot
	const IntRectangle Well(0, 21, 8, 6);   // around a list
}
