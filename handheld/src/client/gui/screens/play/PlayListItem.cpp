#include "PlayListItem.h"
#include "../../Font.h"
#include "../../../Minecraft.h"

PlayListItem::PlayListItem()
:	GuiElement(true, true, 0, 0, 0, 32),
	main(0, ""),
	detail(1),
	buttons{ &main }
{
}

void PlayListItem::addDetailButton(Minecraft* mc, const IntRectangle& icon) {
	detail.init(mc, "gui/gui.png", icon, (float)icon.w, (float)icon.h);
	detail.width = 32;
	buttons.push_back(&detail);
}

void PlayListItem::setupPositions() {
	main.width = width;
	if (buttons.size() > 1) {
		main.width -= detail.width;
		detail.x = x + main.width;
	}
	main.x = x;
	main.y = detail.y = y;
	main.height = detail.height = height;
}

void PlayListItem::render(Minecraft* mc, int xm, int ym) {
	for (Button* button : buttons)
		button->render(mc, xm, ym);
	renderContent(mc);
}

int PlayListItem::getTextColor() const {
	return tintColor(TEXT_COLOR, main.selected ? ControlState::Hovered : ControlState::Normal);
}

void PlayListItem::drawRight(Minecraft* mc, const std::string& text, int edge, int top, int color) {
	drawString(mc->font, text, main.x + main.width - edge - mc->font->width(text), y + top, color);
}
