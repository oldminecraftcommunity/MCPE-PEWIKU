#include "ButtonBackground.h"
#include "NinePatch.h"
#include "../../renderer/states/EnableState.h"

void ButtonBackground::init(Minecraft* mc, const IntRectangle& up, const IntRectangle& down) {
	NinePatchFactory atlas(mc->textures, "gui/spritesheet.png");
	normal.reset(atlas.createSymmetrical(up, 2, 2));
	pressed.reset(atlas.createSymmetrical(down, 2, 2));
}

ButtonBackground::State ButtonBackground::getState(bool active, bool down, bool hovered) {
	if (!active) return State::Disabled;
	return down ? State::Pressed : hovered ? State::Hovered : State::Normal;
}

int ButtonBackground::getTextColor(State state) {
	switch (state) {
	case State::Disabled: return 0xff8c817d;
	case State::Hovered: return 0xffffffa0;
	case State::Pressed: return 0xffcdb9a6;
	default: return 0xffe0e0e0;
	}
}

void ButtonBackground::draw(State state, int x, int y, int width, int height) {
	auto& layer = state == State::Pressed ? pressed : normal;
	if (!layer) return;
	const float shade = state == State::Disabled ? 0.62f : 1.0f;
	glColor4f2(shade, shade, shade, 1);
	layer->setSize((float)width, (float)height);
	layer->draw(Tesselator::instance, (float)x, (float)y);
	if (state == State::Hovered) {
		// The skin added to itself gets lighter and keeps its hue
		EnableState blend(GL_BLEND);
		glBlendFunc2(GL_SRC_ALPHA, GL_ONE);
		glColor4f2(1, 1, 1, 0.2f);
		layer->draw(Tesselator::instance, (float)x, (float)y);
		glBlendFunc2(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
	}
	glColor4f2(1, 1, 1, 1);
}
