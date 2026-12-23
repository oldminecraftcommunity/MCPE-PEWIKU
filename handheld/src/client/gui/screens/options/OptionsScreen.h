#pragma once

#include "../MenuScreen.h"
#include <memory>

class IconButton;
class ScrollList;
struct Icon;

// Opened from the main menu or from the pause, over the game
class OptionsScreen : public MenuScreen
{
public:
    explicit OptionsScreen(bool fromPause = false);
    ~OptionsScreen() override;

    void init() override;
    void setupPositions() override;
    bool isInGameScreen() override { return fromPause; }

protected:
    void close() override;
    void renderBackdrop() override;
    void keyPressed(int key) override;

private:
    struct Category {
        std::unique_ptr<IconButton> button;
        std::unique_ptr<ScrollList> options;
    };

    ScrollList& addCategory(const Icon& icon);
    void choose(int category);

    const bool fromPause;
    std::vector<Category> categories;
    int chosenCategory = 0;
};
