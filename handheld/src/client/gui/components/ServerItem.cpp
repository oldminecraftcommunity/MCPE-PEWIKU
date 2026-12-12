#include "ServerItem.h"
#include "PlayListText.h"
#include "../Font.h"
#include "../screens/ProgressScreen.h"
#include "../screens/WorldDeleteScreen.h"
#include "../../Minecraft.h"
#include "../../renderer/Textures.h"

void ServerItem::join(Minecraft* mc, const PingedCompatibleServer& server) {
	mc->joinMultiplayer(server);
	mc->setScreen(new ProgressScreen());
}

void ServerItem::renderStatus(Minecraft* mc, const PingedCompatibleServer& server) {
	const int iconSpace = 17;
	if (server.players >= 0)
		drawRight(mc, std::to_string(server.players) + '/' + std::to_string(server.maxPlayers), iconSpace, 6, getTextColor());
	drawRight(mc, PlayListText::withNumber("playscreen.latency", server.latency), iconSpace, 18, getTextColor());
}

LanServerItem::LanServerItem(const PingedCompatibleServer& server)
:	server(server)
{
}

void LanServerItem::tick(Minecraft*) {
	++ticks;
}

void LanServerItem::renderContent(Minecraft* mc) {
	drawString(mc->font, server.name.C_String(), x + 5, y + 6, main.selected ? SELECTED_COLOR : 0xffbbbbff);
	drawString(mc->font, I18n::get("playscreen.remoteWorld") + ' ' + server.address.ToString(false), x + 5, y + 18, getTextColor());
	renderStatus(mc, server);

	mc->textures->loadAndBindTexture("gui/spritesheet.png");
	glColor4f2(1, 1, 1, 1);
	blit(x + width - 14, y + 9, 192, (2 - ticks / 4 % 3) * 24, 12, 12, 24, 24);
}

void LanServerItem::buttonClicked(Minecraft* mc, Button*) {
	join(mc, server);
}

SavedServerItem::SavedServerItem(Minecraft* mc, const ServerBrowser& browser, const ServerBrowser::SavedServer& saved)
:	browser(browser),
	saved(saved)
{
	addDetailButton(mc, IntRectangle(182, 10, 11, 11));
}

void SavedServerItem::tick(Minecraft*) {
	++ticks;
}

void SavedServerItem::renderContent(Minecraft* mc) {
	static const char* const searching[] = { "O o o", "o O o", "o o O", "o O o" };
	const PingedCompatibleServer* answer = browser.getAnswer(saved);
	const ExternalServer& server = saved.server;

	drawString(mc->font, answer ? answer->name.C_String() : searching[ticks / 2 % 4], x + 5, y + 6,
		main.selected ? SELECTED_COLOR : answer ? TITLE_COLOR : TEXT_COLOR);
	drawString(mc->font, server.name + ": " + server.address + ':' + std::to_string(server.port), x + 5, y + 18, getTextColor());
	if (answer) renderStatus(mc, *answer);

	mc->textures->loadAndBindTexture("gui/gui.png");
	glColor4f2(1, 1, 1, 1);
	blit(main.x + main.width - 14, y + 11, answer ? 200 : 182, 0, 9, 10);
}

void SavedServerItem::buttonClicked(Minecraft* mc, Button* button) {
	if (button == &detail) {
		mc->setScreen(new ServerDeleteScreen(saved.server));
		return;
	}
	if (const RakNet::SystemAddress* address = saved.lookup.getAddress()) {
		PingedCompatibleServer server;
		server.address = *address;
		join(mc, server);
	}
}
