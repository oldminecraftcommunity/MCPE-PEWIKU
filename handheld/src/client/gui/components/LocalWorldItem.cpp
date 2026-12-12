#include "LocalWorldItem.h"
#include "PlayListText.h"
#include "../Font.h"
#include "../screens/CreateWorldScreen.h"
#include "../screens/ProgressScreen.h"
#include "../../Minecraft.h"
#include "../../../platform/time.h"
#include "../../../world/level/LevelSettings.h"

LocalWorldItem::LocalWorldItem(Minecraft* mc, const LevelSummary& world)
:	world(world),
	gameMode(I18n::get(world.gameType == GameType::Survival
		? "createWorldScreen.gameMode.survival" : "createWorldScreen.gameMode.creative")),
	lastPlayed(PlayListText::lastPlayed(getEpochTimeS(), world.lastPlayed)),
	size(PlayListText::size(world.sizeOnDisk))
{
	addDetailButton(mc, IntRectangle(182, 21, 12, 11));
}

void LocalWorldItem::renderContent(Minecraft* mc) {
	drawString(mc->font, world.name, x + 5, y + 5, main.selected ? SELECTED_COLOR : TITLE_COLOR);
	drawString(mc->font, gameMode, x + 5, y + 16, getTextColor());
	drawString(mc->font, lastPlayed, x + 15 + mc->font->width(gameMode), y + 16, getTextColor());
	drawRight(mc, size, 5, 5, getTextColor());
}

void LocalWorldItem::buttonClicked(Minecraft* mc, Button* button) {
	if (button == &detail) {
		mc->setScreen(new CreateWorldScreen(world));
		return;
	}
	mc->cancelLocateMultiplayer();
	mc->selectLevel(world.id, world.name, LevelSettings::None());
	mc->hostMultiplayer();
	mc->setScreen(new ProgressScreen());
}
