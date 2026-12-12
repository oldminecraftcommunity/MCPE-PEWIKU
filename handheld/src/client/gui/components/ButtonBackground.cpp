#include "ButtonBackground.h"
#include "NinePatch.h"

void ButtonBackground::init(Minecraft* mc, const IntRectangle& up, const IntRectangle& down) {
	NinePatchFactory atlas(mc->textures, "gui/spritesheet.png");
	normal.reset(atlas.createSymmetrical(up, 2, 2));
	pressed.reset(atlas.createSymmetrical(down, 2, 2));
}

int ButtonBackground::getTextColor(ControlState state, bool pressedAgain) {
	if (pressedAgain) return tintColor(getTextColor(state), ControlState::Pressed);
	switch (state) {
	case ControlState::Disabled: return 0xff8c817d;
	case ControlState::Hovered: return 0xffffffa0;
	case ControlState::Pressed: return 0xffcdb9a6;
	default: return 0xffe0e0e0;
	}
}

void ButtonBackground::draw(ControlState state, int x, int y, int width, int height) {
	auto& layer = state == ControlState::Pressed ? pressed : normal;
	if (!layer) return;
	layer->setSize((float)width, (float)height);
	drawShaded(state == ControlState::Disabled ? 0.62f : 1.0f, state == ControlState::Hovered, [&] {
		layer->draw(Tesselator::instance, (float)x, (float)y);
	});
}
