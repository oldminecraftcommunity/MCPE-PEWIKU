#pragma once

#include "../ConfirmScreen.h"
#include "../../../../network/ExternalServerFile.h"
#include "../../../../world/level/storage/LevelStorageSource.h"

class WorldDeleteScreen : public ConfirmScreen {
public:
	explicit WorldDeleteScreen(const LevelSummary& world);
protected:
	void postResult(bool isOk) override;
private:
	const std::string worldId;
};

class ServerDeleteScreen : public ConfirmScreen {
public:
	explicit ServerDeleteScreen(const ExternalServer& server);
protected:
	void postResult(bool isOk) override;
private:
	const int serverId;
};
