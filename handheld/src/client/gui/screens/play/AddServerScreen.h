#pragma once

#include "../../Screen.h"
#include "../../components/TextBox.h"
#include "../../components/buttons/HeaderButton.h"
#include "../../components/HeaderBar.h"

class AddServerScreen : public Screen {
public:
	AddServerScreen();

	void init() override;
	void setupPositions() override;
	void render(int xm, int ym, float a) override;
	bool handleBackEvent(bool isDown) override;
	bool isInGameScreen() override { return false; }

protected:
	void buttonClicked(Button* button) override;
	void keyPressed(int key) override;

private:
	void add();

	HeaderBar header;
	HeaderButton back;
	TextButton addServer;
	GuiElement panel;
	TextBox nameBox, addressBox, portBox;
};
