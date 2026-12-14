#include "PlayerListItem.h"
#include "../../components/buttons/ImageButton.h"
#include "../../Font.h"
#include "../../../Minecraft.h"
#include "../../../player/LocalPlayer.h"

PlayerListItem::PlayerListItem(Minecraft* mc, const Player& player)
:	GuiElement(true, true, 0, 0, 0, 15),
	name(player.name),
	isLocal(&player == mc->player)
{
	setBackground(mc, "gui/spritesheet.png", IntRectangle(0, 54, 3, 3), 1, 1);
}

void PlayerListItem::render(Minecraft* mc, int xm, int ym) {
	GuiElement::render(mc, xm, ym);
	mc->font->drawShadow(name, x + 3.f, y + 4.f, isLocal ? 0xff808080 : 0xffffffff);
}
