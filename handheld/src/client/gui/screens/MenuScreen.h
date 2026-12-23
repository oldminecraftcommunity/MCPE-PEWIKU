#pragma once

#include "../Screen.h"
#include "../components/HeaderBar.h"
#include "../components/buttons/HeaderButton.h"

// A screen of the main menu: a header with a title and "Back" on the darkened panorama
class MenuScreen : public Screen
{
public:
    void setupPositions() override;
    void render(int xm, int ym, float a) override;
    bool handleBackEvent(bool isDown) override;
    bool isInGameScreen() override { return false; }

protected:
    explicit MenuScreen(const std::string& titleId);

    // Where "Back" leads
    virtual void close() = 0;
    virtual void renderBackdrop();
    void keyPressed(int key) override;

    // At the right end of the header, each next one closer to the middle
    void addHeaderButton(Button& button);

    HeaderBar header;
    HeaderButton back;
};
