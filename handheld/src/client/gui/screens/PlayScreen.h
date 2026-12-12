#pragma once

#include "../Screen.h"
#include "../components/PackedScrollContainer.h"
#include "../components/touch/HeaderButton.h"
#include "../components/touch/THeader.h"
#include "../../../network/ServerBrowser.h"
#include "../../../world/level/storage/LevelStorageSource.h"
#include <memory>

class LanServerItem;
class PlayListItem;

// The servers and the worlds of the player in one list
class PlayScreen : public Screen {
public:
	PlayScreen();

	void init() override;
	void setupPositions() override;
	void tick() override;
	void render(int xm, int ym, float a) override;
	void removed() override;
	bool handleBackEvent(bool isDown) override;
	bool isInGameScreen() override { return false; }

protected:
	void buttonClicked(Button* button) override;
	void mouseClicked(int x, int y, int button) override;
	void mouseReleased(int x, int y, int button) override;
	Button* hoveredButtonAt(int x, int y) override;
	void mouseScrolled(int x, int y, int delta) override;
	void keyPressed(int key) override;

private:
	void buildList();
	void addRow(PlayListItem* row);
	void updateLanServers();
	Button* rowButtonAt(int x, int y);
	void releaseRowButton();

	Touch::THeader header;
	Touch::HeaderButton back, create;
	GuiElement panel;

	LevelSummaryList worlds;
	std::unique_ptr<ServerBrowser> servers;
	PackedScrollContainer list;
	std::vector<PlayListItem*> rows; // owned by the list
	std::vector<LanServerItem*> lanRows;

	Button* pressedRowButton = nullptr;
	int pressX = 0, pressY = 0;
};
