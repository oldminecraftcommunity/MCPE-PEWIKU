#include "InventoryTab.h"
#include "../../components/ControlState.h"
#include "../../components/NinePatch.h"
#include "../../../renderer/entity/ItemRenderer.h"

InventoryTab::InventoryTab(Minecraft* minecraft, const ItemInstance& icon, bool isOnTheRight)
:	Button(-1, ""),
	icon(icon),
	background(NinePatchFactory(minecraft->textures, "gui/spritesheet.png").createSymmetrical(
		isOnTheRight ? IntRectangle(65, 55, 14, 14) : IntRectangle(49, 43, 14, 14), 3, 3))
{
}

InventoryTab::~InventoryTab() = default;

void InventoryTab::renderBg(Minecraft* minecraft, int xm, int ym)
{
	const float shade = chosen ? 1.0f : hovered(minecraft, xm, ym) ? 0.6f : 0.75f;
	background->setSize((float)width, (float)height);
	drawShaded(shade, selected && !chosen, [&] {
		background->draw(Tesselator::instance, (float)x, (float)y);
	});
}

void InventoryTab::renderFace(Minecraft* minecraft, int xm, int ym)
{
	const bool down = hovered(minecraft, xm, ym);
	const float size = (height - (down ? 2 : 0)) * 0.64f;
	ItemRenderer::renderGuiItem(minecraft->textures, &icon,
		x + (width - size) / 2, y + (height - size) / 2, size, chosen || selected ? 1.0f : 0.7f);
}
