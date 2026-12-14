#ifndef NET_MINECRAFT_CLIENT_GUI_COMPONENTS__OptionsItem_H__
#define NET_MINECRAFT_CLIENT_GUI_COMPONENTS__OptionsItem_H__

#include "../../components/GuiElementContainer.h"
#include "../../../Options.h"

// The name of an option on the left, its control on the right
class OptionsItem : public GuiElementContainer {
public:
	OptionsItem(const Options::Option*, GuiElement* control);

	void render(Minecraft*, int, int) override;
	void setupPositions() override;
	void tick(Minecraft*) override;
	GuiElement* controlAt(int x, int y);

private:
	const Options::Option* option;
};

#endif /*NET_MINECRAFT_CLIENT_GUI_COMPONENTS__OptionsItem_H__*/
