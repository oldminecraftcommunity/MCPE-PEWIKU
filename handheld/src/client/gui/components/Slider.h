#ifndef NET_MINECRAFT_CLIENT_GUI_COMPONENTS__Slider_H__
#define NET_MINECRAFT_CLIENT_GUI_COMPONENTS__Slider_H__

#include "GuiElement.h"
#include "../../Options.h"
#include <vector>

class Slider : public GuiElement {
public:
	Slider(Minecraft*, const Options::Option*, float minimum, float maximum);
	Slider(Minecraft*, const Options::Option*, const std::vector<int>& steps);

	void render(Minecraft*, int, int) override;
	void mouseClicked(Minecraft*, int x, int y, int button) override;
	void mouseReleased(Minecraft*, int x, int y, int button) override;
	void tick(Minecraft*) override;

private:
	void moveTo(Minecraft*, int pointer);
	void snapToStep(Minecraft*);

	const Options::Option* option;
	std::vector<int> steps; // empty for a continuous option
	float minimum = 0, maximum = 1;
	float percentage = 0;
	bool dragging = false;
};

#endif /*NET_MINECRAFT_CLIENT_GUI_COMPONENTS__Slider_H__*/
