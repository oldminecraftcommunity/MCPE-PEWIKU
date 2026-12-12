#include "CraftButton.h"
#include "../../../Minecraft.h"
#include "../../../renderer/entity/ItemRenderer.h"
#include "../../../../locale/I18n.h"
#include <sstream>

CraftButton::CraftButton() : Touch::TButton(-1, I18n::get("inventoryScreen.craft")) {}

void CraftButton::renderFace(Minecraft* minecraft, int xm, int ym)
{
	static const int IconSize = 16, Gap = 5;
	std::ostringstream count;
	count << result.count << "x";

	Font* font = minecraft->font;
	const bool down = active && hovered(minecraft, xm, ym);
	const ControlState state = getControlState(active, false, selected || down);
	const int color = ButtonBackground::getTextColor(state);
	const int countX = font->width(msg) + Gap;
	const int iconX = countX + font->width(count.str()) + 1;
	const int left = x + (width - iconX - IconSize) / 2;
	const int top = y + height / 2 + (down ? 1 : 0);

	drawString(font, msg, left, top - 4, color);
	drawString(font, count.str(), left + countX, top - 4, color);
	ItemRenderer::renderGuiItem(minecraft->textures, &result,
		(float)(left + iconX), (float)(top - IconSize / 2), IconSize, active ? 1.0f : 0.5f);
}
