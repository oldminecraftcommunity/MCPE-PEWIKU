#include "InventoryTab.h"
#include "../../style/Frames.h"
#include "../../../Minecraft.h"
#include "../../../renderer/entity/ItemRenderer.h"

static const int IconSize = 16;

InventoryTab::InventoryTab(const ItemInstance& icon, bool isOnTheRight)
:	icon(icon),
	isOnTheRight(isOnTheRight)
{
}

void InventoryTab::renderBackground(Minecraft* minecraft, ControlState state)
{
	const float shade = chosen ? 1.0f : state == ControlState::Pressed ? 0.6f : 0.75f;
	drawShaded(shade, state == ControlState::Hovered, [&] {
		Frames::draw(minecraft, isOnTheRight ? Frames::TabOnRight : Frames::TabOnLeft, getArea());
	});
}

void InventoryTab::renderFace(Minecraft* minecraft, ControlState state)
{
	const bool isBright = chosen || state == ControlState::Hovered;
	const int down = state == ControlState::Pressed && !chosen ? 1 : 0;
	ItemRenderer::renderGuiItem(minecraft->textures, &icon,
		x + (width - IconSize) / 2.0f, y + (height - IconSize) / 2.0f + down, (float)IconSize, isBright ? 1.0f : 0.7f);
}
