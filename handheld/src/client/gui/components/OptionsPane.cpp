#include "OptionsPane.h"
#include "OptionsGroup.h"
#include "Slider.h"
#include "TextBox.h"
#include "../Screen.h"
#include "../../Minecraft.h"
#include "../../../platform/input/Mouse.h"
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
	PackedScrollContainer::setupPositions();
}

GuiElement* OptionsPane::controlAt(int mx, int my) {
	GuiElement* group = childAt(mx, my);
	return group ? static_cast<OptionsGroup*>(group)->controlAt(mx, my) : nullptr;
}

void OptionsPane::mouseClicked(Minecraft* mc, int mx, int my, int button) {
	if (button != MouseAction::ACTION_LEFT) return;
	pressY = my;
	pressed = controlAt(mx, my);

	dragged = dynamic_cast<Slider*>(pressed);
	if (dragged) {
		scrollInputEnabled = false;
		dragged->mouseClicked(mc, mx, my, button);
	}
}

void OptionsPane::mouseReleased(Minecraft* mc, int mx, int my, int button) {
	if (button != MouseAction::ACTION_LEFT || !pressed) return;
	GuiElement* control = pressed;
	pressed = nullptr;

	if (dragged) {
		dragged = nullptr;
		scrollInputEnabled = true;
		control->mouseReleased(mc, mx, my, button);
		return;
	}

	// A press that moved was scrolling the list
	if (std::abs(my - pressY) > 2 || control != controlAt(mx, my)) return;
	if (auto* box = dynamic_cast<TextBox*>(control)) {
		mc->screen->focusTextBox(box);
	} else {
		control->mouseClicked(mc, mx, my, button);
		control->mouseReleased(mc, mx, my, button);
	}
}
