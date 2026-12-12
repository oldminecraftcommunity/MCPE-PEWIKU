#ifndef NET_MINECRAFT_CLIENT_GUI_COMPONENTS__OptionsPane_H__
#define NET_MINECRAFT_CLIENT_GUI_COMPONENTS__OptionsPane_H__

#include "PackedScrollContainer.h"

class OptionsGroup;
class Slider;

// The scrolling list of one category of options
class OptionsPane : public PackedScrollContainer {
public:
	OptionsGroup& createOptionsGroup(const std::string& labelId);

	void setupPositions() override;
	void mouseClicked(Minecraft*, int x, int y, int button) override;
	void mouseReleased(Minecraft*, int x, int y, int button) override;

private:
	GuiElement* controlAt(int x, int y);

	GuiElement* pressed = nullptr;
	Slider* dragged = nullptr;
	int pressY = 0;
};

#endif /*NET_MINECRAFT_CLIENT_GUI_COMPONENTS__OptionsPane_H__*/
