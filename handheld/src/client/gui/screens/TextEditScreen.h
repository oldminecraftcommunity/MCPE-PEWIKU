#pragma once

#include "../Screen.h"
#include "../components/buttons/IconButton.h"

class SignTileEntity;

// The text of a sign
class TextEditScreen : public Screen
{
public:
    explicit TextEditScreen(SignTileEntity* sign);

    void init() override;
    void setupPositions() override;
    void tick() override;
    void render(int xm, int ym, float a) override;

    bool handleBackEvent(bool isDown) override;
    void keyPressed(int key) override;
    void keyboardNewChar(char c) override;

private:
    // NULL if the sign was broken while the screen is open
    SignTileEntity* findSign() const;

    const int x, y, z;
    int line = 0;
    IconButton close;
};
