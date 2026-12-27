#pragma once

#include "TextBox.h"
#include <vector>

// A text box on a dark ground. A secret one has an eye that shows the letters or hides them behind dots. On a phone the
// page makes room for the keyboard, so the text is typed in its place there too.
class TextField : public TextBox
{
public:
    static constexpr int Height = 22;

    explicit TextField(const std::string& text = "", int maxLength = 16);

    void setSecret(bool showsLetters);
    /// The field shows its text in several lines and grows with it. Call after each change of the text
    /// @param maxLines The end of a longer text stays visible
    void wrap(Font& font, int maxLines);
    bool isFullScreen() const override { return false; }

    GuiControl* controlAt(int x, int y) override;
    bool owns(const GuiControl& control) const override;
    void setupPositions() override;
    void render(Minecraft* minecraft, int xm, int ym) override;

private:
    // Both return where the text ends
    int renderText(Font& font, int left, int space, int color);
    int renderDots(Minecraft* minecraft, int left, int space);

    Button eye;
    bool isSecret = false, isShown = true;
    std::vector<std::string> lines; // empty when one line is enough
};
