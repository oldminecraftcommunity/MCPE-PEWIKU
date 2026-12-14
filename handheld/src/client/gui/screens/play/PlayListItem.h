#pragma once

#include "../../components/GuiElement.h"
#include "../../components/buttons/IconButton.h"
#include "../../components/buttons/TextButton.h"
#include <vector>

// A row of the play screen: a wide button with texts over it and, for some rows, a small one at the end
class PlayListItem : public GuiElement {
public:
	const std::vector<Button*>& getButtons() const { return buttons; }
	virtual void buttonClicked(Minecraft*, Button*) = 0;

	void setupPositions() override;
	void render(Minecraft*, int xm, int ym) override;

protected:
	PlayListItem();
	// The icon is a part of gui/gui.png
	void addDetailButton(Minecraft*, const IntRectangle& icon);
	virtual void renderContent(Minecraft*) = 0;
	// The edge is the distance from the right side of the wide button
	void drawRight(Minecraft*, const std::string& text, int edge, int top, int color);

	// The texts under the title get lighter together with the button
	int getTextColor() const;

	static const int TITLE_COLOR = 0xffffffff;
	static const int SELECTED_COLOR = 0xffffffa0;
	static const int TEXT_COLOR = 0xffbbbbbb;

	TextButton main;
	IconButton detail;

private:
	std::vector<Button*> buttons;
};
