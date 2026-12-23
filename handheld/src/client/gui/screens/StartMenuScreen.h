#pragma once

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
    TextButton play;
    IconButton settings, language;
    IntRectangle title;
    std::string copyrightString, gameVersion;
    double splashTimer = 0;
};
