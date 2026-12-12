#include "TButton.h"
#include "../ImageButton.h"
#include "../../../Minecraft.h"
#include "../../../renderer/Textures.h"
#include "../../../renderer/Tesselator.h"
#include "../../../gui/Font.h"
#include "../../../renderer/gles.h"

namespace Touch {

//
// TButton
//

TButton::TButton(int id, const std::string& msg)
:	super(id, msg)
{
	width = 66;
	height = 26;
}

TButton::TButton(int id, int x, int y, const std::string& msg)
:	super(id, x, y, msg)
{
	width = 66;
	height = 26;
}

TButton::TButton(int id, int x, int y, int w, int h, const std::string& msg)
:	super(id, x, y, w, h, msg)
{
}

void TButton::renderFace(Minecraft* mc, int mx, int my) {
	const bool down = active && (toggled || hovered(mc, mx, my));
	const bool hover = selected || hovered(mc, mx, my) || (outlined && toggled);
	const auto state = ButtonBackground::getState(active, toggled && !outlined, hover);
	const int color = textColor && state == ButtonBackground::State::Normal ? textColor : ButtonBackground::getTextColor(state);
	drawCenteredString(mc->font, msg, x + width / 2, y + (height - 8) / 2 + (down ? 1 : 0), color);
}

void TButton::renderBg(Minecraft* minecraft, int xm, int ym) {
	if (outlined) {
		if (toggled) {
			fill(x, y, x + width, y + 1, 0xffffffff);
			fill(x, y + height - 1, x + width, y + height, 0xffffffff);
			fill(x, y + 1, x + 1, y + height - 1, 0xffffffff);
			fill(x + width - 1, y + 1, x + width, y + height - 1, 0xffffffff);
			glEnable2(GL_BLEND);
		}
		return;
	}
	if (!skin.initialized())
		skin.init(minecraft, IntRectangle(8, 32, 8, 8), IntRectangle(0, 32, 8, 8));
	const bool down = toggled || hovered(minecraft, xm, ym);
	skin.draw(ButtonBackground::getState(active, down, selected), x, y, width, height);
}

}
