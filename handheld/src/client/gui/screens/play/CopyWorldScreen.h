#pragma once

#include "../../Screen.h"
#include "../../components/TextBox.h"
#include "../../components/buttons/HeaderButton.h"
#include "../../components/HeaderBar.h"

// Asks for the name of the copy of the host's world
class CopyWorldScreen : public Screen {
public:
	explicit CopyWorldScreen(const std::string& levelId);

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
	HeaderBar header;
	HeaderButton back;
	TextButton save;
	GuiElement panel;
	TextBox nameBox;
};
