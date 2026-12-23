#pragma once

#include "GuiElement.h"
#include <string>
#include <vector>

class Button;
class Font;

// A bar with a title in the middle and buttons at both ends, which belong to the screen
class HeaderBar : public GuiElement
{
public:
    static constexpr int Height = 26;

    explicit HeaderBar(const std::string& titleId);

    void setTitle(const std::string& id) { titleId = id; }

    // Takes the texts in the current language
    void layout(Font& font);
    void render(Minecraft* minecraft, int xm, int ym) override;

    std::vector<Button*> left, right; // from the edges to the middle

private:
    std::string titleId;
    std::string title;
    int titleX = 0;
};
