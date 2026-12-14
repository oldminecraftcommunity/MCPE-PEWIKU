#include "GuiElement.h"
#include "../style/NinePatch.h"
#include "../../renderer/states/EnableState.h"

GuiElement::GuiElement( bool active/*=false*/, bool visible/*=true*/, int x /*= 0*/, int y /*= 0*/, int width/*=24*/, int height/*=24*/ )
: active(active),
  visible(visible),
  x(x),
  y(y),
  width(width),
  height(height),
  color(0) {
}

GuiElement::~GuiElement() = default;

void GuiElement::render( Minecraft* minecraft, int xm, int ym ) {
	if (color) {
		fill(x, y, x + width, y + height, color);
	} else if (backgroundNinePatch) {
		EnableState blend(GL_BLEND);
		glBlendFunc2(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
		glColor4f2(1, 1, 1, 1);
		backgroundNinePatch->setSize((float)width, (float)height);
		backgroundNinePatch->draw(Tesselator::instance, (float)x, (float)y);
	}
}

bool GuiElement::pointInside( int px, int py ) {
	if(px >= this->x && px < this->x + this->width) {
		if(py >= this->y && py < this->y + this->height) {
			return true;
		}
	}
	return false;
}

void GuiElement::setVisible(bool visible) {
	this->visible = visible;
}

void GuiElement::clearBackground() {
	color = 0;
	backgroundNinePatch.reset();
}

void GuiElement::setActiveAndVisibility(bool b) {
	active = b;
	visible = b;
}

void GuiElement::setActiveAndVisibility(bool act, bool vis) {
	active = act;
	visible = vis;
}

void GuiElement::setBackground(Minecraft* minecraft, const std::string& texture, const IntRectangle& src, int xCut, int yCut) {
	clearBackground();
	backgroundNinePatch.reset(NinePatchFactory(minecraft->textures, texture).createSymmetrical(src, xCut, yCut));
}

void GuiElement::setBackground(unsigned int color) {
	this->color = color;
}
