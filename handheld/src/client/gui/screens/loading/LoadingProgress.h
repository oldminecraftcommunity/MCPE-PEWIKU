#pragma once

#include "LoadingState.h"
#include "../../Font.h"
#include "../../components/GuiElement.h"
#include "../../components/ProgressBar.h"
#include <string>

// The stage in words with its numbers, the bar of the steps under it and the time it all takes
class LoadingProgress : public GuiElement
{
public:
    static constexpr int Gap = 3;
    static constexpr int Height = 2 * Font::DefaultLineHeight + 2 * Gap + ProgressBar::Height;

    explicit LoadingProgress(Loading::Purpose purpose);

    // The texts are made anew only when they change
    void show(const Loading::State& state, int seconds);

    void setupPositions() override;
    void render(Minecraft* minecraft, int xm, int ym) override;

private:
    // Fits the texts in the width
    void place(Font& font);

    const Loading::Purpose purpose;
    Loading::State shown;
    int shownSeconds = -1;
    ProgressBar bar;
    std::string stage, numbers, time;
    bool isPlaced = false;
    std::string shownStage;
    int numbersX = 0, timeX = 0;
};
