#pragma once

#include "../../components/TextBox.h"
#include <vector>

class Font;

// The black bar with the text that the player types. It grows upwards with the number of lines.
class ChatInput : public TextBox
{
public:
    ChatInput();

    // Call after every change of the text
    void layout(Font* font, int width, int bottom);
    void render(Minecraft*, int xm, int ym) override;
    // The chat stays visible above the system keyboard
    bool isFullScreen() const override { return false; }

private:
    std::vector<std::string> lines;
};
