#pragma once

#include "../Screen.h"
#include "../components/TextBox.h"
#include "../components/touch/HeaderButton.h"
#include "../components/touch/THeader.h"

class AddExternalServerScreen : public Screen {
public:
	AddExternalServerScreen();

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

	Touch::THeader header;
	Touch::HeaderButton back;
	Touch::TButton addServer;
	GuiElement panel;
	TextBox nameBox, addressBox, portBox;
};
