#pragma once

#include "../../Screen.h"
#include "../../components/buttons/CategoryButton.h"
#include "../../components/buttons/IconButton.h"
#include "../../components/TextBox.h"
#include "../../components/buttons/HeaderButton.h"
#include "../../components/HeaderBar.h"
#include "../../../../world/level/storage/LevelData.h"
#include "../../../../world/level/storage/LevelStorageSource.h"

// Creates a world or changes an existing one
class CreateWorldScreen : public Screen {
public:
	CreateWorldScreen();
	explicit CreateWorldScreen(const LevelSummary& world);

	void init() override;
	void setupPositions() override;
	void render(int xm, int ym, float a) override;
	bool handleBackEvent(bool isDown) override;
	bool isInGameScreen() override { return false; }

protected:
	void buttonClicked(Button* button) override;
	void keyPressed(int key) override;
	void textBoxUpdated(TextBox* box) override;

private:
	CreateWorldScreen(bool isEditing, const LevelSummary& world);
	void updateTabButtons();
	void setGameType(int type);
	void setAlwaysDay(bool isOn);
	void setAdvanced(bool isOn);
	void renameWorld();
	void saveWorld();
	void createWorld();
	int getSeed() const;

	const bool isEditing;
	const LevelSummary world;
	LevelData levelData;
	bool isLoaded = false; // false for a new world too
	bool isAdvanced = false;
	int gameType;

	HeaderBar header;
	HeaderButton back;
	HeaderButton action; // "Advanced" or "Delete"
	IconButton addServer;
	GuiElement panel;
	TextBox nameBox, seedBox;
	CategoryButton survival, creative;
	CategoryButton oldType, infiniteType, flatType;
	OptionButton alwaysDay;
	TextButton create;

	Button* selectedMode;
	Button* selectedType;
};
