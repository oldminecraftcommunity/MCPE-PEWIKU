#pragma once

#include "ControlState.h"
#include "Sheet.h"
#include "../IntRectangle.h"

class Minecraft;

struct Icon {
	enum Kind {
		White,   // takes the colour of a text and gets the same shadow
		Shaded,  // white with a drawn shadow, which takes the last row and the last column
		Colored, // gets lighter or darker
	};

	Sheet sheet;
	IntRectangle rect;
	Kind kind;
};

namespace Icons {
	constexpr Icon Close    = { Sheets::Controls, {  0, 16, 10, 10 }, Icon::White };
	constexpr Icon Camera   = { Sheets::Controls, { 16, 16, 14, 11 }, Icon::White };
	constexpr Icon Sections = { Sheets::Controls, { 32, 16, 11,  9 }, Icon::White };
	constexpr Icon Tabs     = { Sheets::Controls, { 48, 16, 11,  8 }, Icon::White };
	constexpr Icon Padlock  = { Sheets::Controls, { 64, 16,  7,  8 }, Icon::White };
	constexpr Icon Worlds   = { Sheets::Controls, { 80, 16, 18, 17 }, Icon::Colored };

	constexpr Icon CraftStructures  = { Sheets::Controls, {  0, 40, 18, 17 }, Icon::Colored };
	constexpr Icon CraftTools       = { Sheets::Controls, { 20, 40, 17, 17 }, Icon::Colored };
	constexpr Icon CraftFoodArmor   = { Sheets::Controls, { 40, 40, 16, 17 }, Icon::Colored };
	constexpr Icon CraftDecorations = { Sheets::Controls, { 60, 40, 18, 17 }, Icon::Colored };

	// The places of the armor, from the head to the feet
	constexpr Icon EmptyArmor[] = {
		{ Sheets::Controls, {  2, 62, 12, 10 }, Icon::Colored },
		{ Sheets::Controls, { 16, 61, 16, 13 }, Icon::Colored },
		{ Sheets::Controls, { 35, 61, 10, 13 }, Icon::Colored },
		{ Sheets::Controls, { 48, 63, 16,  9 }, Icon::Colored },
	};

	// Of the furnace: what is left of the fuel and how much is ready
	constexpr Icon Flames      = { Sheets::Controls, { 64, 60, 14, 13 }, Icon::Colored };
	constexpr Icon EmptyFlames = { Sheets::Controls, { 80, 60, 14, 13 }, Icon::Colored };
	constexpr Icon Arrow       = { Sheets::Controls, {  0, 78, 22, 15 }, Icon::Colored };
	constexpr Icon EmptyArrow  = { Sheets::Controls, { 24, 78, 22, 15 }, Icon::Colored };

	constexpr Icon Settings = { Sheets::Touch, { 219,  0, 20, 20 }, Icon::Shaded };
	constexpr Icon Language = { Sheets::Touch, { 224, 21, 19, 20 }, Icon::Shaded };
	constexpr Icon Edit     = { Sheets::Gui, { 182, 21, 11, 11 }, Icon::Shaded };
	constexpr Icon Delete   = { Sheets::Gui, { 182, 10, 11, 11 }, Icon::Colored };
	constexpr Icon Antenna  = { Sheets::Sprites, { 96, 0, 12, 12 }, Icon::Colored };

	constexpr Icon OpenKeyboard  = { Sheets::Sprites, { 36, 0, 13, 11 }, Icon::Shaded };
	constexpr Icon CloseKeyboard = { Sheets::Sprites, { 36, 9, 12,  8 }, Icon::Shaded };
	constexpr Icon SendMessage   = { Sheets::Sprites, { 48, 4, 12, 12 }, Icon::Shaded };

	constexpr Icon GameOptions     = { Sheets::Options, { 134,  0, 28, 28 }, Icon::Colored };
	constexpr Icon ControlOptions  = { Sheets::Options, { 106,  0, 28, 28 }, Icon::Colored };
	constexpr Icon GraphicsOptions = { Sheets::Options, { 134, 28, 28, 28 }, Icon::Colored };

	// In its natural size, with the colour multiplied
	void draw(Minecraft* minecraft, const Icon& icon, float x, float y, int color = 0xffffffff);
	// Only a part of the icon, in its place
	void drawPart(Minecraft* minecraft, const Icon& icon, float x, float y, const IntRectangle& part);
	// In the middle of a control, a pixel lower while it is down
	void draw(Minecraft* minecraft, const Icon& icon, const IntRectangle& control, ControlState state, float scale = 1);
}
