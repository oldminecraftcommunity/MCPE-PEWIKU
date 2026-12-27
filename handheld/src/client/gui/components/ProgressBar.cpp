#include "ProgressBar.h"
#include "ProgressBarLayout.h"
#include "../style/Colors.h"
#include "../../../platform/time.h"

ProgressBar::ProgressBar(int steps) : GuiElement(0, Height), steps(steps > 0 ? steps : 1) {}

void ProgressBar::setProgress(int step, float newFraction) {
    current = step;
    fraction = newFraction;
}

void ProgressBar::render(Minecraft*, int, int) {
    constexpr int Inset = 2; // the line is thinner than the element
    for (int i = 0; i < steps; ++i) {
        const IntRectangle part = ProgressBarLayout::step(getArea(), steps, i);
        const int top = part.y + Inset, bottom = part.bottom() - Inset;
        fill(part.x, top, part.right(), bottom, ControlColors::DoneTrack);
        if (i > current) continue;

        ProgressBarLayout::Span filled = {0, part.w};
        if (i == current)
            filled = fraction < 0 ? ProgressBarLayout::runner(part.w, getTimeS())
                                  : ProgressBarLayout::Span{0, ProgressBarLayout::fill(part.w, fraction)};
        if (filled.width > 0)
            fill(part.x + filled.x, top, part.x + filled.x + filled.width, bottom, ControlColors::Done);
    }
}
