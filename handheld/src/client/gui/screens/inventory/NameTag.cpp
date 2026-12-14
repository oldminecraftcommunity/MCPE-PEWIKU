#include "NameTag.h"
#include "../../style/ControlState.h"
#include "../../style/FrameSprites.h"
#include "../../style/NinePatch.h"
#include "../../Gui.h"
#include "../../../Minecraft.h"
#include "../../../../platform/input/Mouse.h"
#include "../../../../util/Mth.h"

static const float PlateShade = 0.7f;
static const int TextColor = 0xfff0f0f0;

// In window pixels: the plate moves with the pointer, and its text keeps whole pixels
static const int PointerOffset = 10;
static const int ScreenMargin = 4;

NameTag::NameTag() : minecraft(nullptr) {}
NameTag::~NameTag() = default;

void NameTag::init(Minecraft* minecraft)
{
	this->minecraft = minecraft;
	plate.reset(NinePatchFactory(minecraft->textures, "gui/spritesheet.png").createSymmetrical(FrameSprites::Raised, 2, 2));
}

void NameTag::render(const std::string& name, int screenWidth)
{
	// About two thirds of the other texts
	const int textScale = (2 * (int)Gui::GuiScale + 2) / 3;
	const int margin = 3 * textScale;
	const int width = minecraft->font->width(name) * textScale + 2 * margin;
	const int height = 8 * textScale + 2 * margin;

	const int right = (int)(screenWidth * Gui::GuiScale) - ScreenMargin;
	const int x = Mth::Max(ScreenMargin, Mth::Min(Mouse::getX() + PointerOffset, right - width));
	const int y = Mth::Max(ScreenMargin, Mouse::getY() - PointerOffset - height);

	const float toGui = Gui::InvGuiScale;
	plate->setSize(width * toGui, height * toGui);
	drawShaded(PlateShade, false, [&] { plate->draw(Tesselator::instance, x * toGui, y * toGui); });

	Tesselator& t = Tesselator::instance;
	glEnable2(GL_BLEND);
	t.scale2d(textScale * toGui, textScale * toGui);
	minecraft->font->drawShadow(name, (float)(x + margin) / textScale, (float)(y + margin) / textScale, TextColor);
	t.resetScale();
}
