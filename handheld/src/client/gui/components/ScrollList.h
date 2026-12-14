#pragma once

#include "DragScroll.h"
#include "GuiElementContainer.h"

// A column of rows that scrolls when it is higher than the area. A row keeps its height and gets the width.
class ScrollList : public GuiElementContainer {
public:
	void setupPositions() override;
	void tick(Minecraft* minecraft) override;
	void render(Minecraft* minecraft, int xm, int ym) override;
	GuiControl* controlAt(int x, int y) override;

	void scrollTo(const GuiElement& element);
	void scrollBy(int pixels);
	// The pointer moves the rows instead of pressing them
	bool isDragged() const { return scroll.isDragged(); }
	// Off while a control such as a slider follows the pointer
	void setScrolling(bool isOn) { canDrag = isOn; }

	int barSpace = 0; // at the right of the rows, for the scroll bar
	int gap = 0;      // between the rows
	int endSpace = 0; // above the first row and under the last one
	bool hasShadedEdges = false;

private:
	void followPointer();
	void placeRows();

	DragScroll scroll;
	int contentHeight = 0;
	bool canDrag = true;
	bool wasDown = true; // a press from before the list does not count
};
