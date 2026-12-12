#include "RenameMPLevelScreen.h"
#include "../Font.h"
#include "../components/ImageButton.h"
#include "../../Minecraft.h"
#include "../../../locale/I18n.h"
#include "../../../platform/input/Keyboard.h"
#include "../../../util/StringUtils.h"
#include "../../../world/level/storage/LevelStorageSource.h"

RenameMPLevelScreen::RenameMPLevelScreen(const std::string& levelId)
:	levelId(levelId),
	header(0, ""),
	back(1),
	save(2, ""),
	nameBox(I18n::get("selectWorld.newWorld"), 16)
{
}

void RenameMPLevelScreen::init() {
	header.msg = I18n::get("copyWorldScreen.header");
	save.msg = I18n::get("copyWorldScreen.save");
	nameBox.name = I18n::get("createWorldScreen.levelName");
	panel.setBackground(minecraft, "gui/spritesheet.png", IntRectangle(34, 43, 14, 14), 3, 3);

	buttons = { &header, &back, &save };
	tabButtons = { &save, &back };
	textBoxes = { &nameBox };
}

void RenameMPLevelScreen::setupPositions() {
	back.setMsg(minecraft, "gui.back", width);
	header.width = width;
	header.height = back.height + 8;

	nameBox.x = 10;
	nameBox.y = 51;
	save.width = (int)(width * 0.43478f);
	save.x = width / 2;
	save.y = height / 2 + 46;

	panel.x = 5;
	panel.y = 36;
	panel.width = width - 10;
	panel.height = save.y + save.height + 5 - panel.y;
}

void RenameMPLevelScreen::render(int xm, int ym, float a) {
	const int white = 0xffffffff;
	renderMenuBackground();
	panel.render(minecraft, xm, ym);
	drawString(font, nameBox.name, 11, 41, white);
	font->drawWordWrap(I18n::get("copyWorldScreen.label"), width / 2 - 3.f, 41, width / 2 - 4.f, white);
	nameBox.render(minecraft, xm, ym);
	Screen::render(xm, ym, a);
}

void RenameMPLevelScreen::buttonClicked(Button* button) {
	if (button == &back) {
		handleBackEvent(false);
	} else if (button == &save) {
		const std::string name = Util::stringTrim(nameBox.text);
		if (name.empty()) return;
		minecraft->getLevelSource()->renameLevel(levelId, name);
		minecraft->screenChooser.setScreen(SCREEN_STARTMENU);
	}
}

void RenameMPLevelScreen::keyPressed(int key) {
	if (key == Keyboard::KEY_ESCAPE) handleBackEvent(false);
	else Screen::keyPressed(key);
}

bool RenameMPLevelScreen::handleBackEvent(bool isDown) {
	if (!isDown && !blurTextBox())
		minecraft->screenChooser.setScreen(SCREEN_STARTMENU);
	return true;
}
