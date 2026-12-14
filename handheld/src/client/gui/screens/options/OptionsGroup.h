#ifndef NET_MINECRAFT_CLIENT_GUI_COMPONENTS__OptionsGroup_H__
#define NET_MINECRAFT_CLIENT_GUI_COMPONENTS__OptionsGroup_H__

#include "../../components/GuiElementContainer.h"
#include "../../../Options.h"

class OptionsGroup : public GuiElementContainer {
public:
	explicit OptionsGroup(const std::string& labelId);

	// The control follows the type of the option. Hidden options are skipped.
	OptionsGroup& addOptionItem(const Options::Option*, Minecraft*);

	void setupPositions() override;
	void render(Minecraft*, int, int) override;
	GuiElement* controlAt(int x, int y);

private:
	GuiElement* createToggle(const Options::Option*, Minecraft*);
	GuiElement* createProgressSlider(const Options::Option*, Minecraft*);
	GuiElement* createStepSlider(const Options::Option*, Minecraft*);
	GuiElement* createTextBox(const Options::Option*, Minecraft*);

	std::string label;
};

#endif /*NET_MINECRAFT_CLIENT_GUI_COMPONENTS__OptionsGroup_H__*/
