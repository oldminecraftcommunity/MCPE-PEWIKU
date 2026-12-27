#include "StepBar.h"
#include "ProgressBarLayout.h"
#include "../style/Colors.h"
#include "../../../platform/time.h"

StepBar::StepBar(int steps) : GuiElement(0, Height), steps(steps > 0 ? steps : 1) {}

void StepBar::setProgress(int step, float newFraction) {
    current = step;
    fraction = newFraction;
}

void StepBar::render(Minecraft*, int, int) {
    constexpr int Gap = 3, Inset = 2; // the line is thinner than the element
    for (int i = 0; i < steps; ++i) {
        const IntRectangle part = ProgressBarLayout::step(getArea(), steps, i, Gap);
        const int top = part.y + Inset, bottom = part.bottom() - Inset;
        fill(part.x, top, part.right(), bottom, ControlColors::DoneTrack);
        if (i > current) continue;

        ProgressBarLayout::Span filled = {0, part.w};
        if (i == current && fraction < 0) filled = ProgressBarLayout::runner(part.w, getTimeS());
        if (i == current && fraction >= 0) filled.width = int(part.w * (fraction > 1 ? 1 : fraction) + 0.5f);
        if (filled.width > 0)
            fill(part.x + filled.x, top, part.x + filled.x + filled.width, bottom, ControlColors::Done);
    }
}
