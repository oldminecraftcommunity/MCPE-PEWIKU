#include "WorldDeleteScreen.h"
#include "../../Minecraft.h"
#include "../../../locale/I18n.h"

WorldDeleteScreen::WorldDeleteScreen(const LevelSummary& world)
:	ConfirmScreen(nullptr, I18n::get("selectWorld.deleteQuestion"),
		"'" + world.name + "' " + I18n::get("selectWorld.deleteWarning"),
		I18n::get("createWorldScreen.delete"), I18n::get("gui.cancel"), 0),
	worldId(world.id)
{
	tabButtonIndex = 1;
}

void WorldDeleteScreen::postResult(bool isOk) {
	if (isOk) minecraft->getLevelSource()->deleteLevel(worldId);
	minecraft->screenChooser.setScreen(SCREEN_PLAY);
}

ServerDeleteScreen::ServerDeleteScreen(const ExternalServer& server)
:	ConfirmScreen(nullptr, I18n::get("selectServer.deleteQuestion"), "'" + server.name + "'",
		I18n::get("createWorldScreen.delete"), I18n::get("gui.cancel"), 0),
	serverId(server.id)
{
	tabButtonIndex = 1;
}

void ServerDeleteScreen::postResult(bool isOk) {
	if (isOk) minecraft->externalServers.remove(serverId);
	minecraft->screenChooser.setScreen(SCREEN_PLAY);
}
