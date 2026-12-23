#pragma once

#include "../GuiControl.h"
#include <functional>

class Font;

// An area that answers to clicks. The look is up to the subclasses.
class Button : public GuiControl
{
public:
    explicit Button(int width = 0, int height = 0);

    void render(Minecraft* minecraft, int xm, int ym) override;
    void click(Minecraft* minecraft) override;
    // Takes the text in the current language and the width for it, if the button has a text
    virtual void translate(Font& font) {}

    std::function<void()> onClick;

protected:
    virtual void renderBackground(Minecraft* minecraft, ControlState state) {}
    virtual void renderFace(Minecraft* minecraft, ControlState state) {}
};
