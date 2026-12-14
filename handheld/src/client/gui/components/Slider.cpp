#include "Slider.h"
#include "../style/ControlState.h"
#include "SliderLayout.h"
#include "../Screen.h"
#include "../../Minecraft.h"
#include "../../renderer/Textures.h"
#include "../../renderer/gles.h"
#include "../../../platform/input/Mouse.h"
#include <algorithm>

Slider::Slider(Minecraft* mc, const Options::Option* option, float minimum, float maximum)
:	GuiElement(true, true, 0, 0, 100, 20),
	option(option),
	minimum(minimum),
	maximum(maximum)
{
	percentage = SliderLayout::clamp((mc->options.getProgressValue(option) - minimum) / (maximum - minimum));
}

Slider::Slider(Minecraft* mc, const Options::Option* option, const std::vector<int>& steps)
:	GuiElement(true, true, 0, 0, 100, 20),
	option(option),
	steps(steps)
{
	const auto current = std::find(steps.begin(), steps.end(), mc->options.getIntValue(option));
	if (current != steps.end())
		percentage = float(current - steps.begin()) / (steps.size() - 1);
}

void Slider::render(Minecraft* mc, int mx, int my) {
	const ControlState state = getControlState(active, held, pointInside(mx, my));
	fill(x + 5, y + 7, x + width - 5, y + 10, tintColor(0xff707070, state));
	if (!steps.empty()) {
		const int spacing = (width - 10) / int(steps.size() - 1);
		for (int i = 0; i < int(steps.size()); ++i) {
			const int left = x + 4 + i * spacing;
			fill(left, y + 5, left + 4, y + 12, tintColor(0xff909090, state));
		}
	}
	mc->textures->loadAndBindTexture("gui/touchgui.png");
	const float left = float(x + SliderLayout::thumb(width, percentage));
	const float inset = held ? 0.5f : 0.f;
	drawInState(state, [&] {
		blit(left + inset, y + inset, 225, 125, 11 - 2 * inset, 17 - 2 * inset, 11, 17);
	});
}

void Slider::mouseClicked(Minecraft* mc, int mx, int my, int button) {
	if (!active || button != MouseAction::ACTION_LEFT || !pointInside(mx, my)) return;
	held = true;
	moveTo(mc, mx);
}

void Slider::mouseReleased(Minecraft* mc, int mx, int, int button) {
	if (!held || button != MouseAction::ACTION_LEFT) return;
	held = false;
	moveTo(mc, mx);
	snapToStep(mc);
}

void Slider::tick(Minecraft* mc) {
	if (!held || !mc->screen) return;
	int mx = Mouse::getX(), my = Mouse::getY();
	mc->screen->toGUICoordinate(mx, my);
	moveTo(mc, mx);
}

void Slider::moveTo(Minecraft* mc, int pointer) {
	percentage = SliderLayout::percentage(x, width, pointer);
	if (!steps.empty()) return;
	const float value = minimum + percentage * (maximum - minimum);
	if (mc->options.getProgressValue(option) != value)
		mc->options.set(option, value);
}

void Slider::snapToStep(Minecraft* mc) {
	if (steps.empty()) return;
	const int step = SliderLayout::nearestStep(percentage, int(steps.size()));
	percentage = float(step) / (steps.size() - 1);
	if (mc->options.getIntValue(option) != steps[step])
		mc->options.set(option, steps[step]);
}
