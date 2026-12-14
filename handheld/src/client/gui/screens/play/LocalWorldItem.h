#pragma once

#include "PlayListItem.h"
#include "../../../../world/level/storage/LevelStorageSource.h"

class LocalWorldItem : public PlayListItem {
public:
	LocalWorldItem(Minecraft*, const LevelSummary& world);
	void buttonClicked(Minecraft*, Button*) override;

protected:
	void renderContent(Minecraft*) override;

private:
	const LevelSummary world;
	std::string gameMode, lastPlayed, size;
};
