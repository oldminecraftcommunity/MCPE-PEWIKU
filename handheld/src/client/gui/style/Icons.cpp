#include "Icons.h"
#include "ButtonSkin.h"
#include "GuiColors.h"
#include "../../Minecraft.h"
#include "../../renderer/Tesselator.h"
#include "../../renderer/Textures.h"

static void drawIcon(Minecraft* minecraft, const Icon& icon, float x, float y, float scale) {
	const IntRectangle& rect = icon.rect;
	const float texel = 1.0f / icon.sheet.size;
	const float right = x + rect.w * scale, bottom = y + rect.h * scale;
	minecraft->textures->loadAndBindTexture(icon.sheet.name);
	Tesselator& t = Tesselator::instance;
	t.begin();
	t.vertexUV(x, bottom, 0, rect.x * texel, rect.bottom() * texel);
	t.vertexUV(right, bottom, 0, rect.right() * texel, rect.bottom() * texel);
	t.vertexUV(right, y, 0, rect.right() * texel, rect.y * texel);
	t.vertexUV(x, y, 0, rect.x * texel, rect.y * texel);
	t.draw();
}

void Icons::draw(Minecraft* minecraft, const Icon& icon, float x, float y, int color) {
	glColor4f2(((color >> 16) & 0xff) / 255.0f, ((color >> 8) & 0xff) / 255.0f, (color & 0xff) / 255.0f, 1);
	drawIcon(minecraft, icon, x, y, 1);
	glColor4f2(1, 1, 1, 1);
}

void Icons::draw(Minecraft* minecraft, const Icon& icon, const IntRectangle& control, ControlState state, float scale) {
	const int x = control.x + (control.w - (int)(icon.rect.w * scale)) / 2;
	const int y = control.y + (control.h - (int)(icon.rect.h * scale)) / 2 + (isDown(state) ? 1 : 0);
	if (icon.isColored) {
		drawInState(state, [&] { drawIcon(minecraft, icon, (float)x, (float)y, scale); });
	} else {
		const int color = state == ControlState::Normal ? GuiColors::White : ButtonSkin::getTextColor(state);
		draw(minecraft, icon, (float)x, (float)y, color);
	}
}
