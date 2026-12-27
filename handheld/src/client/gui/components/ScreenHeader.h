#pragma once

#include "GuiElement.h"
#include <string>
#include <vector>

class Button;
class Font;

// The bar at the top of a screen. The buttons belong to the screen. Two titles share the bar: each one names the
// half under it.
class ScreenHeader : public GuiElement
{
public:
    static constexpr int Height = 27; // with the dark line under it
    static constexpr int ButtonHeight = 20;

    explicit ScreenHeader(const std::string& titleId, const std::string& secondTitleId = "");

    void setTitle(const std::string& id) { titles[0].id = id; }
    // A quiet text in the right corner, with a padlock when nothing can be changed here
    void setNote(const std::string& text, bool isLocked = false);

    // Takes the texts in the current language
    void layout(Font& font);
    void render(Minecraft* minecraft, int xm, int ym) override;

    std::vector<Button*> left, right; // from the edges to the middle

private:
    struct Title {
        std::string id;
        std::string text;
        int x = 0;
    };
    std::vector<Title> titles;
    std::string note;
    bool isNoteLocked = false;
};
