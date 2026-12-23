#pragma once

#include "../../components/buttons/IconButton.h"
#include <string>

// A row of the play screen: a click starts the game, and a small button at the end does something else
class PlayRow : public Button
{
public:
    static constexpr int Height = 34;

    // Null when the row has none
    IconButton* getDetail() { return detail.visible ? &detail : nullptr; }

    GuiControl* controlAt(int x, int y) override;
    bool owns(const GuiControl& control) const override;
    void setupPositions() override;
    void render(Minecraft* minecraft, int xm, int ym) override;

protected:
    PlayRow();
    void addDetail(const Icon& icon, const std::function<void()>& onClick);

    // Where the icon or the picture is
    IntRectangle getPictureArea() const { return IntRectangle(x + 4, y + 4, Height - 8, Height - 8); }
    // The texts of one line. The right one is more important: the left one gets the space that remains.
    void drawLine(Font* font, int line, const std::string& left, int color, const std::string& right = "");

private:
    IconButton detail;
};
