#pragma once

#include "../Screen.h"
#include "../components/TextBlock.h"
#include "../components/buttons/TextButton.h"
#include <functional>
#include <memory>
#include <string>

// A message with a row of answers under it, on the darkened panorama. A subclass can show something of its own
// between the text and the answers.
class MessageScreen : public Screen
{
public:
    MessageScreen(const std::string& title, const std::string& text);

    // The keys choose the last answer first, and Escape gives it
    TextButton& addAnswer(const std::string& label, ButtonColor color, std::function<void(Minecraft&)> action);

    void setupPositions() override;
    void render(int xm, int ym, float a) override;
    bool handleBackEvent(bool isDown) override;
    bool isInGameScreen() override { return false; }

protected:
    void keyPressed(int key) override;

    // Under the others
    void addText(const std::string& text, int color);
    void renderBackdrop();
    // Keeps its height, gets the width of the text
    void setBody(GuiElement& element) { body = &element; }

private:
    TextBlock message;
    GuiElement* body = nullptr;
    std::vector<std::unique_ptr<TextButton>> answers;
};
