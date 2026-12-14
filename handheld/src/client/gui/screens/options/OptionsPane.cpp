#include "OptionsPane.h"
#include "OptionsGroup.h"
#include "../../components/Slider.h"
#include "../../components/TextBox.h"
#include "../../Screen.h"
#include "../../../Minecraft.h"
#include "../../../../platform/input/Mouse.h"
#include <cstdlib>

OptionsGroup& OptionsPane::createOptionsGroup(const std::string& labelId) {
	auto* group = new OptionsGroup(labelId);
	addChild(group);
	return *group;
}

void OptionsPane::setupPositions() {
	// The list needs the heights of the groups
	for (auto* group : children) {
		group->width = width;
		group->setupPositions();
	}
	ScrollList::setupPositions();
}

GuiElement* OptionsPane::controlAt(int mx, int my) {
	GuiElement* group = childAt(mx, my);
	return group ? static_cast<OptionsGroup*>(group)->controlAt(mx, my) : nullptr;
}

bool OptionsPane::isScrolling(int pointerY) const {
	return !dragged && std::abs(pointerY - pressY) > 2;
}

void OptionsPane::endPress() {
	if (pressed) pressed->held = false;
	pressed = nullptr;
	dragged = nullptr;
	scrollInputEnabled = true;
}

void OptionsPane::mouseClicked(Minecraft* mc, int mx, int my, int button) {
	if (button != MouseAction::ACTION_LEFT) return;
	endPress();
	pressY = my;
	pressed = controlAt(mx, my);
	if (!pressed) return;
	pressed->held = true;

	dragged = dynamic_cast<Slider*>(pressed);
	if (dragged) {
		scrollInputEnabled = false;
		dragged->mouseClicked(mc, mx, my, button);
	}
}

void OptionsPane::mouseReleased(Minecraft* mc, int mx, int my, int button) {
	if (button != MouseAction::ACTION_LEFT || !pressed) return;
	GuiElement* control = pressed;
	const bool isClick = !dragged && !isScrolling(my) && control == controlAt(mx, my);
	if (dragged) dragged->mouseReleased(mc, mx, my, button);
	endPress();

	if (!isClick) return;
	if (auto* box = dynamic_cast<TextBox*>(control)) {
		mc->screen->focusTextBox(box);
	} else {
		control->mouseClicked(mc, mx, my, button);
		control->mouseReleased(mc, mx, my, button);
	}
}

void OptionsPane::tick(Minecraft* mc) {
	if (pressed) {
		int mx = Mouse::getX(), my = Mouse::getY();
		mc->screen->toGUICoordinate(mx, my);
		if (isScrolling(my)) endPress();
	}
	ScrollList::tick(mc);
}
