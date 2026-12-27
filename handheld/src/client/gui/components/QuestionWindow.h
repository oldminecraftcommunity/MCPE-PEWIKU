#pragma once

#include "GuiElementContainer.h"
#include "../style/ButtonSkin.h"
#include <functional>
#include <string>
#include <vector>

class Font;
class Screen;
class TextButton;
class TextField;

// Asks something over a screen, which gets no presses meanwhile. A press next to the window does nothing.
class QuestionWindow : public GuiElementContainer
{
public:
    QuestionWindow(const std::string& title, const std::string& text);

    // From left to right. The first one leaves everything as it is
    TextButton&
    addButton(const std::string& text, const std::function<void()>& onClick, ButtonColor color = ButtonColor::Grey);
    // The window makes room for the keyboard
    TextField& addField(TextField* newField);
    TextField* getField() const { return field; }
    // Stands where the text does, until it is empty
    void setError(const std::string& text) { error = text; }
    // Nothing is darkened when the window is the only thing on the screen
    void setShade(bool hasShade) { isShaded = hasShade; }

    /// Also after each change of the texts
    /// @param visibleHeight Of the screen above the keyboard
    void layout(Font& font, int screenWidth, int screenHeight, int visibleHeight);
    void render(Minecraft* minecraft, int xm, int ym) override;
    /// Escape presses the first button. Enter presses the last one, but not a red one
    /// @return False for the keys of the field
    bool keyPressed(Minecraft* minecraft, int key);

private:
    const std::string title, text;
    std::string error;
    TextField* field = nullptr;
    std::vector<TextButton*> buttons;
    bool isShaded = true;

    IntRectangle screen;
    std::vector<std::string> lines;
    bool hasTitle = true, hasLines = true;
    int titleY = 0, linesY = 0;
};

/// "Cancel" and one more answer, which acts
void askQuestion(
    Screen& screen, const std::string& title, const std::string& text, const std::string& answer, ButtonColor color,
    const std::function<void()>& act
);
