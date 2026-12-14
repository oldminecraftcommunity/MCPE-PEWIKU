#include "TextButton.h"
#include "../../style/FrameSprites.h"
#include "ImageButton.h"
#include "../../../Minecraft.h"
#include "../../../renderer/Textures.h"
#include "../../../renderer/Tesselator.h"
#include "../../Font.h"
#include "../../../renderer/gles.h"

//
// TextButton
//

TextButton::TextButton(int id, const std::string& msg)
:	super(id, msg)
{
	width = 66;
	height = 26;
}

TextButton::TextButton(int id, int x, int y, const std::string& msg)
:	super(id, x, y, msg)
{
	width = 66;
	height = 26;
}

TextButton::TextButton(int id, int x, int y, int w, int h, const std::string& msg)
:	super(id, x, y, w, h, msg)
{
}

void TextButton::renderFace(Minecraft* mc, int mx, int my) {
	const bool held = hovered(mc, mx, my);
	const bool chosen = toggled && !outlined;
	const auto state = getControlState(active, chosen, selected || held || (outlined && toggled));
	const int color = textColor && state == ControlState::Normal ? textColor
		: ButtonSkin::getTextColor(state, chosen && held);
	drawLabel(mc, active && (toggled || held), color);
}

void TextButton::renderBg(Minecraft* minecraft, int xm, int ym) {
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
		skin.init(minecraft, FrameSprites::Raised, FrameSprites::Sunken);
	const bool down = toggled || hovered(minecraft, xm, ym);
	skin.draw(getControlState(active, down, selected), x, y, width, height);
}
