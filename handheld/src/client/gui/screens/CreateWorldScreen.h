#pragma once

#include "../Screen.h"
#include "../components/CategoryButton.h"
#include "../components/ImageWithBackground.h"
#include "../components/TextBox.h"
#include "../components/touch/HeaderButton.h"
#include "../components/touch/THeader.h"
#include "../../../world/level/storage/LevelData.h"
#include "../../../world/level/storage/LevelStorageSource.h"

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

	Touch::THeader header;
	Touch::HeaderButton back;
	Touch::HeaderButton action; // "Advanced" or "Delete"
	ImageWithBackground addServer;
	GuiElement panel;
	TextBox nameBox, seedBox;
	CategoryButton survival, creative;
	CategoryButton oldType, infiniteType, flatType;
	OptionButton alwaysDay;
	Touch::TButton create;

	Button* selectedMode;
	Button* selectedType;
};
