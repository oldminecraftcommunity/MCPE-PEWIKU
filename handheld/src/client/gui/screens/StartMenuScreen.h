#pragma once

#include "../Screen.h"
#include "../components/Button.h"
#include "StartMenuLayout.h"
#include "../components/ImageWithBackground.h"
#include "../components/touch/TButton.h"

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
	Touch::TButton play;
	ImageWithBackground settings, language;
	StartMenuLayout::Rect title{};
	std::string copyrightString, gameVersion;
	double splashTimer = 0;
};
