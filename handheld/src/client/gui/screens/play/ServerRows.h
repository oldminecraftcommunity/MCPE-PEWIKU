#pragma once

#include "PlayRow.h"
#include "../../../../network/ServerBrowser.h"

class ServerRow : public PlayRow {
public:
	void tick(Minecraft* minecraft) override { ++ticks; }

protected:
	void join(Minecraft* minecraft, const PingedCompatibleServer& server);
	// The waves of the antenna run while the server answers
	void renderAntenna(Minecraft* minecraft, bool isOnline);
	static std::string getStatus(const PingedCompatibleServer& server);

	int ticks = 0;
};

// A game that was found in the local network
class LanServerRow : public ServerRow {
public:
	LanServerRow(Minecraft* minecraft, const PingedCompatibleServer& server);

	PingedCompatibleServer server;

protected:
	void renderFace(Minecraft* minecraft, ControlState state) override;
};

// A server that the player added by address. The browser must live longer than the row.
class SavedServerRow : public ServerRow {
public:
	SavedServerRow(Minecraft* minecraft, const ServerBrowser& browser, const ServerBrowser::SavedServer& saved);

protected:
	void renderFace(Minecraft* minecraft, ControlState state) override;

private:
	const ServerBrowser& browser;
	const ServerBrowser::SavedServer& saved;
};
