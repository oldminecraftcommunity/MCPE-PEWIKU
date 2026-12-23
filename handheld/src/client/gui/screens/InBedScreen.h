#pragma once

#include "../Screen.h"
#include "../components/buttons/TextButton.h"

class InBedScreen : public Screen
{
public:
    InBedScreen();

    void setupPositions() override;
    void render(int xm, int ym, float a) override;
    bool showsMessages() override { return true; }

protected:
    void keyPressed(int key) override;

private:
    void standUp();

    TextButton wakeUp;
};
