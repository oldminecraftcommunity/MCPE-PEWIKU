#pragma once

#include "../GuiControl.h"
#include <functional>
#include <string>

// A value on a scale as wide as the row, with its name and its text above
class SliderRow : public GuiControl
{
public:
    // Without steps the scale is continuous
    explicit SliderRow(const std::string& text, int steps = 0);

    // The player's own drag is stronger until the release
    void setShare(float newShare);
    void setStep(int step);
    float getShare() const { return share; }
    int getStep() const;

    // Only the scale takes a press, the name above it scrolls the list
    GuiControl* controlAt(int x, int y) override;
    void render(Minecraft* minecraft, int xm, int ym) override;
    void tick(Minecraft* minecraft) override;
    void press(Minecraft* minecraft) override;
    void release(Minecraft* minecraft) override;
    bool takesDrags() const override { return true; }
    // The keys have nothing to change it with
    void collectControls(std::vector<GuiControl*>&) override {}

    std::string text;
    // The text of a value, for the one under the thumb too
    std::function<std::string(const SliderRow&)> describe;
    // While the thumb moves; with steps after the release, when it is another one
    std::function<void()> onChange;
    int inset = 0;

private:
    void followPointer();

    const int steps;
    float share = 0;
    int lastStep = 0; // before the drag
};
