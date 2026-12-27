#pragma once

#include "ContinueButton.h"
#include "StartMenuLayout.h"
#include "../Screen.h"
#include "../components/buttons/IconButton.h"
#include "../components/buttons/TextButton.h"

class StartMenuScreen : public Screen
{
public:
    StartMenuScreen();
    void init() override;
    void setupPositions() override;
    void render(int xm, int ym, float a) override;
    bool handleBackEvent(bool isDown) override;
    bool isInGameScreen() override { return false; }

private:
    void renderLogo();
    void renderSplash();

    ContinueButton continueLast; // makes the first world when there is none
    TextButton play, settings;
    IconButton language;
    StartMenuLayout::Layout layout = {};
    std::string copyrightString, gameVersion;
    double splashTimer = 0;
};
