#include "PauseScreen.h"
#include "../options/OptionsScreen.h"
#include "PlayerListItem.h"
#include "../../../Minecraft.h"
#include "../../../../locale/I18n.h"
#include "../../../../world/entity/player/Player.h"
#include "../../../../world/level/Level.h"
#include <algorithm>

PauseScreen::PauseScreen()
:	back(1, ""),
	options(2, ""),
	quit(3, ""),
	quitAndCopy(4, ""),
	thirdPerson(&Options::Option::THIRD_PERSON),
	playersChanged(true)
{
	ImageDef image;
	image.name = "gui/touchgui.png";
	image.setSrc(IntRectangle(160, 175, 39, 31));
	image.width = 26;
	image.height = 21;
	thirdPerson.setImageDef(image, true);
}

PauseScreen::~PauseScreen() {
	if (minecraft && minecraft->level)
		minecraft->level->removeListener(this);
}

void PauseScreen::init() {
	back.msg = I18n::get("pauseScreen.back");
	options.msg = I18n::get("pauseScreen.options");
	quit.msg = I18n::get("pauseScreen.quit");
	quitAndCopy.msg = I18n::get("pauseScreen.quitAndCopy");

	buttons = { &back, &options, &quit };
#if !defined(RPI)
	if (minecraft->isOnlineClient())
		buttons.push_back(&quitAndCopy);
#endif
	tabButtons = buttons;

	thirdPerson.updateImage(&minecraft->options);
	buttons.push_back(&thirdPerson);

	playerList.setBackground(minecraft, "gui/spritesheet.png", IntRectangle(0, 53, 3, 4), 1, 1);
	minecraft->level->addListener(this);
}

void PauseScreen::setupPositions() {
	const int column = width / 20;
	const int spacing = 32;
	// Four buttons don't fit a low screen from the usual place
	const int bottom = height - 4 - back.height;
	int top = (std::min)(48, bottom - spacing * ((int)tabButtons.size() - 1));
	for (Button* button : tabButtons) {
		button->x = column;
		button->y = top;
		button->width = column * 8;
		top += spacing;
	}

	thirdPerson.x = column;
	thirdPerson.y = 8;

	playerList.x = width - column * 9;
	playerList.y = height / 10;
	playerList.width = column * 8;
	playerList.height = height / 10 * 8;
	playerList.setupPositions();
}

void PauseScreen::rebuildPlayerList() {
	playerList.clearAll();
	for (const Player* player : minecraft->level->players)
		playerList.addChild(new PlayerListItem(minecraft, *player));
	playerList.setupPositions();
}

void PauseScreen::entityAdded(Entity* entity) {
	if (entity->isPlayer()) playersChanged = true;
}

void PauseScreen::entityRemoved(Entity* entity) {
	if (entity->isPlayer()) playersChanged = true;
}

void PauseScreen::tick() {
	super::tick();
	if (playersChanged && minecraft->level) {
		playersChanged = false;
		rebuildPlayerList();
	}
	playerList.tick(minecraft);
}

void PauseScreen::render(int xm, int ym, float a) {
	fill(0, 0, width, height, 0x7f000000);
	super::render(xm, ym, a);
	playerList.render(minecraft, xm, ym);
	drawCenteredString(font, I18n::get("pauseScreen.header"), back.x + back.width / 2, back.y - 17, 0xffffffff);
}

void PauseScreen::mouseScrolled(int x, int y, int scrollDelta) {
	if (playerList.pointInside(x, y))
		playerList.scrollBy(scrollDelta * 15);
}

void PauseScreen::buttonClicked(Button* button) {
	if (button == &back) minecraft->setScreen(NULL);
	else if (button == &options) minecraft->setScreen(new OptionsScreen(true));
	else if (button == &quit) minecraft->leaveGame();
	else if (button == &quitAndCopy) minecraft->leaveGame(true);
	else if (button == &thirdPerson) thirdPerson.toggle(&minecraft->options);
}
