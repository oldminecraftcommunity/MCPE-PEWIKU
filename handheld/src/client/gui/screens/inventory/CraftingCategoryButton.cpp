#include "CraftingCategoryButton.h"
#include "../../components/ScrollingPane.h"
#include "../../style/ButtonSkin.h"
#include "../../style/Frames.h"

static const float IconScale = 0.75f; // of the pictures, which are 32 pixels wide

CraftingCategoryButton::CraftingCategoryButton(const Icon& icon)
:	IconButton(icon, Size + GapToList, Size)
{
}

void CraftingCategoryButton::renderBackground(Minecraft* minecraft, ControlState state)
{
	if (!chosen) {
		ButtonSkin::draw(minecraft, getFace(), state);
		return;
	}
	// Without its right side the frame and the bottom of the list become one
	const int border = Frames::Border;
	Frames::draw(minecraft, Frames::Well, IntRectangle(x, y, width + border, height), Frames::Parts::WithoutRightSide);
	fill(x + border, y + border, x + width + border, y + height - border, ScrollingPane::BackgroundColor);
}

void CraftingCategoryButton::renderFace(Minecraft* minecraft, ControlState state)
{
	// The picture of the chosen one stays in its place
	Icons::draw(minecraft, icon, getFace(), state == ControlState::Chosen ? ControlState::Normal : state, IconScale);
}
