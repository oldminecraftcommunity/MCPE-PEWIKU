#pragma once

#include "../Screen.h"
#include "../components/TextBox.h"
#include "../components/touch/HeaderButton.h"
#include "../components/touch/THeader.h"

// Asks for the name of the copy of the host's world
class RenameMPLevelScreen : public Screen {
public:
	explicit RenameMPLevelScreen(const std::string& levelId);

	void init() override;
	void setupPositions() override;
	void render(int xm, int ym, float a) override;
	bool handleBackEvent(bool isDown) override;
	bool isInGameScreen() override { return false; }

protected:
	void buttonClicked(Button* button) override;
	void keyPressed(int key) override;

private:
	const std::string levelId;
	Touch::THeader header;
	Touch::HeaderButton back;
	Touch::TButton save;
	GuiElement panel;
	TextBox nameBox;
};
