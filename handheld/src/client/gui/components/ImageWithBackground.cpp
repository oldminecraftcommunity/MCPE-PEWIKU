#include "ImageWithBackground.h"
#include "../../Minecraft.h"
#include "../../renderer/Tesselator.h"
#include "../../renderer/Textures.h"
#include "../../renderer/TextureData.h"

ImageWithBackground::ImageWithBackground(int id) : Button(id, "") {}

void ImageWithBackground::init(Minecraft* mc, const std::string& texture, const IntRectangle& icon, float w, float h) {
	skin.init(mc, IntRectangle(112, 0, 8, 67), IntRectangle(120, 0, 8, 67));
	image.name = texture;
	image.setSrc(icon);
	image.width = w;
	image.height = h;
}

void ImageWithBackground::renderBg(Minecraft* mc, int mx, int my) {
	const bool down = active && hovered(mc, mx, my);
	skin.draw(ButtonBackground::getState(active, down, selected), x, y, width, height);
	scale += down ? -0.025f : 0.025f;
	if (scale < 0.95f) scale = 0.95f;
	if (scale > 1.f) scale = 1.f;
}

void ImageWithBackground::renderFace(Minecraft* mc, int mx, int my) {
	const auto id = mc->textures->loadAndBindTexture(image.name);
	const auto* data = mc->textures->getTemporaryTextureData(id);
	const auto* src = image.getSrc();
	if (!data || !src || !data->w || !data->h) return;
	const float u = float(src->x) / data->w + 0.001f;
	const float v = float(src->y) / data->h + 0.001f;
	const float u1 = float(src->x + src->w) / data->w - 0.001f;
	const float v1 = float(src->y + src->h) / data->h - 0.001f;
	const float cx = x + width * 0.5f, cy = y + height * 0.5f;
	const float dx = image.width * 0.5f * scale, dy = image.height * 0.5f * scale;
	Tesselator& t = Tesselator::instance;
	t.begin();
	t.color(!active ? 0xff808080 : selected ? 0xffffffa0 : 0xffffffff);
	t.vertexUV(cx-dx, cy-dy, blitOffset, u, v);
	t.vertexUV(cx-dx, cy+dy, blitOffset, u, v1);
	t.vertexUV(cx+dx, cy+dy, blitOffset, u1, v1);
	t.vertexUV(cx+dx, cy-dy, blitOffset, u1, v);
	t.draw();
}
