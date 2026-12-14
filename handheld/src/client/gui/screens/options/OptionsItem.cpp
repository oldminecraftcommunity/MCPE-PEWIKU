#include "OptionsItem.h"
#include "../../components/buttons/ImageButton.h"
#include "../../Font.h"
#include "../../../Minecraft.h"

OptionsItem::OptionsItem(const Options::Option* option, GuiElement* control)
:	GuiElementContainer(true, true),
	option(option)
{
	addChild(control);
}

void OptionsItem::setupPositions() {
	GuiElement* control = children.front();
	control->x = x + width - control->width - 15;
	control->y = y;
	height = control->height;
}

GuiElement* OptionsItem::controlAt(int mx, int my) {
	GuiElement* control = children.front();
	return control->active && control->pointInside(mx, my) ? control : nullptr;
}

void OptionsItem::tick(Minecraft* mc) {
	GuiElement* control = children.front();
	control->active = mc->options.canModify(option);
	if (auto* toggle = dynamic_cast<OptionButton*>(control))
		toggle->updateImage(&mc->options);
	GuiElementContainer::tick(mc);
}

void OptionsItem::render(Minecraft* mc, int mx, int my) {
	mc->font->drawShadow(mc->options.getMessage(option), (float)x, float(y + (height - 8) / 2), 0xffbbbbbb);
	GuiElementContainer::render(mc, mx, my);
}
