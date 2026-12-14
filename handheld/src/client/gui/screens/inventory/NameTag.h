#pragma once
#include "../../GuiComponent.h"
#include <memory>
#include <string>

class Minecraft;
class NinePatchLayer;

// The name of the item under the pointer, on a small plate next to the pointer
class NameTag : public GuiComponent {
public:
	NameTag();
	~NameTag();

	void init(Minecraft* minecraft);
	void render(const std::string& name, int screenWidth);
private:
	Minecraft* minecraft;
	std::unique_ptr<NinePatchLayer> plate;
};
