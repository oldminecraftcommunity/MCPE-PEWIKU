#pragma once

#include "PlayListItem.h"
#include "../../../../network/ServerBrowser.h"

class ServerItem : public PlayListItem {
protected:
	void join(Minecraft*, const PingedCompatibleServer& server);
	// The numbers of players and the latency
	void renderStatus(Minecraft*, const PingedCompatibleServer& server);
};

// A server that was found in the local network
class LanServerItem : public ServerItem {
public:
	explicit LanServerItem(const PingedCompatibleServer& server);
	void tick(Minecraft*) override;
	void buttonClicked(Minecraft*, Button*) override;

	PingedCompatibleServer server;

protected:
	void renderContent(Minecraft*) override;

private:
	int ticks = 0;
};

// A server that the player added by address. The browser must live longer than the row.
class SavedServerItem : public ServerItem {
public:
	SavedServerItem(Minecraft*, const ServerBrowser& browser, const ServerBrowser::SavedServer& saved);
	void tick(Minecraft*) override;
	void buttonClicked(Minecraft*, Button*) override;

protected:
	void renderContent(Minecraft*) override;

private:
	const ServerBrowser& browser;
	const ServerBrowser::SavedServer& saved;
	int ticks = 0;
};
