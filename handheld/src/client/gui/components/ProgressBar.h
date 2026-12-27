#pragma once

#include "GuiElement.h"

// The steps of a long task as flat parts of one line. The steps before the current one are full; the current one
// fills up, or a block runs in it while its progress is not known.
class ProgressBar : public GuiElement
{
public:
    static constexpr int Height = 10;

    explicit ProgressBar(int steps = 1);

    void setSteps(int count) { steps = count > 0 ? count : 1; }
    // A negative fraction is not known
    void setProgress(int step, float newFraction);

    void render(Minecraft* minecraft, int xm, int ym) override;

private:
    int steps;
    int current = 0;
    float fraction = -1;
};
