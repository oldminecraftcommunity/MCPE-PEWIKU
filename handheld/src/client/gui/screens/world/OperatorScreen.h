#pragma once

#include "../../Screen.h"

// Over the game: the host asks an operator for the password. Closes when the host agrees or takes the question back, or
// on "Not now"
class OperatorScreen : public Screen
{
public:
    void init() override;
    void tick() override;
    bool isInGameScreen() override { return true; }
    bool closeOnPlayerHurt() override { return true; }

private:
    void ask();

    int waitedTicks = 0;
};
