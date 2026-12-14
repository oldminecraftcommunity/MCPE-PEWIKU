#include "OptionsGroup.h"
#include "../../components/buttons/ImageButton.h"
#include "OptionsItem.h"
#include "../../components/Slider.h"
#include "../../components/TextBox.h"
#include "../../Font.h"
#include "../../../Minecraft.h"
#include "../../../../locale/I18n.h"

OptionsGroup::OptionsGroup(const std::string& labelId)
:	GuiElementContainer(true, true),
	label(I18n::get(labelId))
{
}

OptionsGroup& OptionsGroup::addOptionItem(const Options::Option* option, Minecraft* mc) {
	if (mc->options.hideOption(option)) return *this;

	GuiElement* control = nullptr;
	if (option == &Options::Option::NAME)
		control = createTextBox(option, mc);
	else if (option->isBoolean())
		control = createToggle(option, mc);
	else if (option->isProgress())
		control = createProgressSlider(option, mc);
	else
		control = createStepSlider(option, mc);

	control->active = mc->options.canModify(option);
	addChild(new OptionsItem(option, control));
	return *this;
}

GuiElement* OptionsGroup::createToggle(const Options::Option* option, Minecraft* mc) {
	ImageDef image;
	image.name = "gui/touchgui.png";
	image.setSrc(IntRectangle(160, 206, 38, 20));
	image.width = 38;
	image.height = 20;
	auto* toggle = new OptionButton(option);
	toggle->setImageDef(image, true);
	toggle->updateImage(&mc->options);
	return toggle;
}

GuiElement* OptionsGroup::createProgressSlider(const Options::Option* option, Minecraft* mc) {
	return new Slider(mc, option, mc->options.getProgrssMin(option), mc->options.getProgrssMax(option));
}

GuiElement* OptionsGroup::createStepSlider(const Options::Option* option, Minecraft* mc) {
	return new Slider(mc, option, mc->options.getValues(option));
}

GuiElement* OptionsGroup::createTextBox(const Options::Option* option, Minecraft* mc) {
	auto* box = new TextBox(mc, option);
	box->setValidChars(TextBox::extendedASCII);
	box->name = I18n::get(option->getCaptionId());
	return box;
}

void OptionsGroup::setupPositions() {
	height = 10;
	for (auto* child : children) {
		child->x = x + 10;
		child->y = y + height;
		child->width = width - 5;
		child->setupPositions();
		height += child->height + 3;
	}
}

void OptionsGroup::render(Minecraft* mc, int mx, int my) {
	mc->font->drawShadow(label, x + 2.f, (float)y, 0xffffffff);
	GuiElementContainer::render(mc, mx, my);
}

GuiElement* OptionsGroup::controlAt(int mx, int my) {
	for (auto* child : children)
		if (child->pointInside(mx, my))
			return static_cast<OptionsItem*>(child)->controlAt(mx, my);
	return nullptr;
}
