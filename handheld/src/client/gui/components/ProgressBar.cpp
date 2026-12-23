#include "ProgressBar.h"
#include "ProgressBarLayout.h"
#include "../style/Frames.h"
#include "../../renderer/gles.h"
#include "../../../platform/time.h"

ProgressBar::ProgressBar(int steps) : GuiElement(0, Height), steps(steps > 0 ? steps : 1) {}

void ProgressBar::setProgress(int step, float fraction) {
    current = step;
    this->fraction = fraction;
}

void ProgressBar::render(Minecraft* minecraft, int, int) {
    glColor4f2(1, 1, 1, 1);
    for (int i = 0; i < steps; ++i) {
        const IntRectangle track = ProgressBarLayout::step(getArea(), steps, i);
        Frames::draw(minecraft, Frames::Field, track);
        if (i > current) continue;

        const IntRectangle inside = track.inset(ProgressBarLayout::Border);
        ProgressBarLayout::Span filled = {0, inside.w};
        if (i == current) {
            filled = fraction < 0 ? ProgressBarLayout::runner(inside.w, getTimeS())
                                  : ProgressBarLayout::Span{0, ProgressBarLayout::fill(inside.w, fraction)};
        }
        if (filled.width > 0)
            Frames::draw(
                minecraft, Frames::GreenRaised, IntRectangle(inside.x + filled.x, inside.y, filled.width, inside.h)
            );
    }
}
