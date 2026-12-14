#pragma once

#include "ControlState.h"
#include "Sheet.h"
#include "../IntRectangle.h"

class Minecraft;

struct Icon {
	Sheet sheet;
	IntRectangle rect;
	bool isColored; // a white icon takes the colour of a text, a coloured one only gets lighter or darker
};

namespace Icons {
	constexpr Icon Close    = { Sheets::Controls, {  0, 16, 10, 11 }, false };
	constexpr Icon Camera   = { Sheets::Controls, { 16, 16, 15, 12 }, false };
	constexpr Icon Sections = { Sheets::Controls, { 32, 16, 12, 10 }, false };
	constexpr Icon Tabs     = { Sheets::Controls, { 48, 16, 12,  9 }, false };
	constexpr Icon Padlock  = { Sheets::Controls, { 64, 16,  7,  8 }, false };

	constexpr Icon Settings = { Sheets::Touch, { 218,  0, 22, 21 }, false };
	constexpr Icon Language = { Sheets::Touch, { 222, 21, 22, 21 }, false };
	constexpr Icon Edit     = { Sheets::Gui, { 182, 21, 12, 11 }, false };
	constexpr Icon Delete   = { Sheets::Gui, { 182, 10, 11, 11 }, true };
	constexpr Icon Antenna  = { Sheets::Sprites, { 96, 0, 12, 12 }, true };
	constexpr Icon Worlds   = { Sheets::Controls, { 80, 16, 18, 17 }, true };

	constexpr Icon OpenKeyboard  = { Sheets::Sprites, { 36, 0, 13, 11 }, false };
	constexpr Icon CloseKeyboard = { Sheets::Sprites, { 36, 9, 12,  8 }, false };
	constexpr Icon SendMessage   = { Sheets::Sprites, { 48, 4, 12, 12 }, false };

	constexpr Icon GameOptions     = { Sheets::Options, { 134,  0, 28, 28 }, true };
	constexpr Icon ControlOptions  = { Sheets::Options, { 106,  0, 28, 28 }, true };
	constexpr Icon GraphicsOptions = { Sheets::Options, { 134, 28, 28, 28 }, true };

	constexpr Icon CraftStructures  = { Sheets::Sprites, {  0, 64, 32, 32 }, true };
	constexpr Icon CraftTools       = { Sheets::Sprites, {  0, 96, 32, 32 }, true };
	constexpr Icon CraftFoodArmor   = { Sheets::Sprites, { 32, 64, 32, 32 }, true };
	constexpr Icon CraftDecorations = { Sheets::Sprites, { 32, 96, 32, 32 }, true };

	// In its natural size, with the colour multiplied
	void draw(Minecraft* minecraft, const Icon& icon, float x, float y, int color = 0xffffffff);
	// In the middle of a control, a pixel lower while it is down
	void draw(Minecraft* minecraft, const Icon& icon, const IntRectangle& control, ControlState state, float scale = 1);
}
