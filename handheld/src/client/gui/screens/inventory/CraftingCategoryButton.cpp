#include "CraftingCategoryButton.h"
#include "../../components/FrameSprites.h"
#include "../../components/ScrollingPane.h"

static const int GapToList = 2;

CraftingCategoryButton::CraftingCategoryButton(Minecraft* minecraft, const IntRectangle& icon)
:	ImageButton(-1, "")
{
	skin.init(minecraft, FrameSprites::Raised, FrameSprites::Well);
	ImageDef image;
	image.name = "gui/spritesheet.png";
	image.width = image.height = Size;
	image.setSrc(icon);
	setImageDef(image, true);
	width = Size + GapToList;
}

void CraftingCategoryButton::renderBg(Minecraft* minecraft, int xm, int ym)
{
	if (chosen) {
		skin.draw(ControlState::Pressed, x, y, width + 1, height);
		fill(x + 1, y + 1, x + width + 1, y + height - 1, ScrollingPane::BackgroundColor);
		return;
	}
	const bool down = active && hovered(minecraft, xm, ym);
	skin.draw(getControlState(active, down, selected), x, y, Size, height);
}
