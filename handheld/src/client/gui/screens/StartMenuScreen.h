#pragma once

#include "../Screen.h"
#include "../components/buttons/Button.h"
#include "StartMenuLayout.h"
#include "../components/buttons/IconButton.h"
#include "../components/buttons/TextButton.h"

class StartMenuScreen : public Screen {
public:
	StartMenuScreen();
	~StartMenuScreen() override;
	void init() override;
	void setupPositions() override;
	void render(int xm, int ym, float a) override;
	void buttonClicked(Button* button) override;
	bool handleBackEvent(bool isDown) override;
	bool isInGameScreen() override { return false; }

private:
	TextButton play;
	IconButton settings, language;
	StartMenuLayout::Rect title{};
	std::string copyrightString, gameVersion;
	double splashTimer = 0;
};
