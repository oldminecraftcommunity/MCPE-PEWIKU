#include "ImageButton.h"
#include "../../style/ControlState.h"
#include "../../../renderer/Tesselator.h"
#include "../../../Minecraft.h"
#include "../../../../platform/log.h"
#include "../../../../util/Mth.h"
#include "../../../renderer/Textures.h"


ImageButton::ImageButton(int id, const std::string& msg)
:	super(id, msg)
{
	setupDefault();
}

ImageButton::ImageButton(int id, const std::string& msg, const ImageDef& imagedef)
:	super(id, msg),
	_imageDef(imagedef)
{
	setupDefault();
}

void ImageButton::setupDefault() {
	width = 48;
	height = 48;
	scaleWhenPressed = true;
}

void ImageButton::setImageDef(const ImageDef& imageDef, bool setButtonSize) {
	_imageDef = imageDef;
	if (setButtonSize) {
		width = (int)_imageDef.width;
		height = (int)_imageDef.height;
	}
}

void ImageButton::render(Minecraft* minecraft, int xm, int ym) {
	if (!visible) return;

	glColor4f2(1, 1, 1, 1);
	renderBg(minecraft, xm, ym);
	renderImage(minecraft, xm, ym);
	renderLabel(minecraft, active && hovered(minecraft, xm, ym));
}

void ImageButton::renderImage(Minecraft* minecraft, int xm, int ym) {
	const float shade = active ? 1.f : 0.5f;
	glColor4f2(shade, shade, shade, 1);
	drawImage(minecraft, active && hovered(minecraft, xm, ym));
	glColor4f2(1, 1, 1, 1);
}

void ImageButton::drawImage(Minecraft* minecraft, bool down) {
	if (_imageDef.name.empty()) return;
	const TextureId texture = minecraft->textures->loadAndBindTexture(_imageDef.name);
	if (!Textures::isTextureIdValid(texture)) return;

	float u0 = 0, u1 = 1, v0 = 0, v1 = 1;
	if (const IntRectangle* src = _imageDef.getSrc()) {
		const TextureData* data = minecraft->textures->getTemporaryTextureData(texture);
		if (!data) return;
		// The second image is to the right of the first one
		const int left = src->x + (isSecondImage(down) ? src->w : 0);
		u0 = left / (float)data->w;
		u1 = (left + src->w) / (float)data->w;
		v0 = src->y / (float)data->h;
		v1 = (src->y + src->h) / (float)data->h;
	}

	const float scale = scaleWhenPressed && down ? 0.95f : 1.f;
	const float hx = _imageDef.width * 0.5f, hy = _imageDef.height * 0.5f;
	const float cx = x + _imageDef.x + hx, cy = y + _imageDef.y + hy;
	const float dx = hx * scale, dy = hy * scale;
	Tesselator& t = Tesselator::instance;
	t.begin();
	t.vertexUV(cx-dx, cy-dy, blitOffset, u0, v0);
	t.vertexUV(cx-dx, cy+dy, blitOffset, u0, v1);
	t.vertexUV(cx+dx, cy+dy, blitOffset, u1, v1);
	t.vertexUV(cx+dx, cy-dy, blitOffset, u1, v0);
	t.draw();
}

void ImageButton::renderLabel(Minecraft* minecraft, bool hovered) {
	Font* font = minecraft->font;
	if (!active) {
		drawCenteredString(font, msg, x + width / 2, y + 16/*(h - 16)*/, 0xffa0a0a0);
	} else {
		if (hovered || selected) {
			drawCenteredString(font, msg, x + width / 2, y + 17/*(h - 16)*/, 0xffffa0);
		} else {
			drawCenteredString(font, msg, x + width / 2, y + 16/*(h - 48)*/, 0xe0e0e0);
		}
	}
}


//
// A toggleable Button
//
OptionButton::OptionButton(const Options::Option* option)
:	_option(option),
	_secondImage(false),
	_isFloat(false),
	super(ButtonId, "")
{
}

OptionButton::OptionButton(bool on)
:	_option(NULL),
	_secondImage(on),
	_isFloat(false),
	super(ButtonId, "")
{
}

OptionButton::OptionButton(const Options::Option* option, float onValue, float offValue)
:	_option(option),
	_secondImage(false),
	_isFloat(true),
	_onValue(onValue),
	_offValue(offValue),
	_current(offValue),
	super(ButtonId, "")
{
}

bool OptionButton::isSecondImage(bool hovered) {
	return _secondImage;
}

void OptionButton::renderImage(Minecraft* minecraft, int xm, int ym) {
	const bool down = active && hovered(minecraft, xm, ym);
	drawInState(getControlState(active, down, selected || isInside(xm, ym)), [&] { drawImage(minecraft, down); });
}

void OptionButton::toggle(Options* options) {
	if (!_option) {
		_secondImage = !_secondImage;
		return;
	}
	if (_isFloat) {
		options->set(_option, (Mth::abs(_current - _onValue) < 0.01f) ? _offValue : _onValue);
	} else {
		options->toggle(_option, 1);
	}
	// Update graphics here
	updateImage(options);
}

void OptionButton::updateImage(Options* options) {
	if (_isFloat) {
		_current = options->getProgressValue(_option);
		_secondImage = Mth::abs(_current - _onValue) < 0.01f;
	} else {
		_secondImage = options->getBooleanValue(_option);
	}
}

void OptionButton::mouseClicked( Minecraft* minecraft, int x, int y, int buttonNum ) {
	if(buttonNum == MouseAction::ACTION_LEFT) {
		if(clicked(minecraft, x, y)) {
			toggle(&minecraft->options);
		}
	}
}
