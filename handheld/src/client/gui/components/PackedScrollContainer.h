#pragma once

#include "GuiElementContainer.h"
#include <memory>

class ScrollingPane;

// Owns the children added through GuiElementContainer. Each child keeps its
// height and fills the available width. Coordinates are logical GUI pixels.
class PackedScrollContainer : public GuiElementContainer {
public:
	PackedScrollContainer();
	~PackedScrollContainer() override;

	void setupPositions() override;
	void tick(Minecraft* mc) override;
	void render(Minecraft* mc, int mx, int my) override;
	GuiElement* childAt(int mx, int my);
	void scrollViewTo(const GuiElement& child);
	void scrollBy(int pixels);

protected:
	// Controls that capture a drag (notably sliders) temporarily own the pointer.
	bool scrollInputEnabled = true;

private:
	void positionChildren();
	std::unique_ptr<ScrollingPane> pane;
	int indicatorTicks = 0;
};
