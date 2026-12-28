#include "SliderRow.h"
#include "SliderRowLayout.h"
#include "SliderSkin.h"
#include "../PageLayout.h"
#include "../../Font.h"
#include "../../Gui.h"
#include "../../style/Colors.h"
#include "../../../Minecraft.h"
#include "../../../../platform/input/Mouse.h"

using namespace SliderRowLayout;

SliderRow::SliderRow(const std::string& text, int steps) : GuiControl(0, Height), text(text), steps(steps) {}

void SliderRow::setShare(float newShare) {
    if (!held) share = clamp(newShare);
}

void SliderRow::setStep(int step) {
    setShare(shareOf(step, steps));
}

int SliderRow::getStep() const {
    return nearestStep(share, steps);
}

GuiControl* SliderRow::controlAt(int px, int py) {
    return py >= y + TouchTop ? GuiControl::controlAt(px, py) : nullptr;
}

void SliderRow::render(Minecraft* minecraft, int, int) {
    Font* font = minecraft->font;
    const ControlState state = getControlState(active, held, selected);
    const int left = x + inset, right = x + width - inset, trackWidth = right - left;

    if (state == ControlState::Hovered)
        fill(PageLayout::hoverGround({x, y, width, Height}, inset, inset), Colors::RowHover);
    const std::string value = describe ? describe(*this) : "";
    const int valueX = right - font->width(value);
    drawString(font, value, valueX, y + TextY, Colors::Dim);
    const int nameColor = !active ? Colors::Off : state == ControlState::Hovered ? Colors::White : Colors::Soft;
    drawString(font, font->cutToWidth(text, (float)(valueX - 6 - left)), left, y + TextY, nameColor);

    const int thumbX = thumb(trackWidth, share), middle = y + MiddleY;
    SliderSkin::drawTrack(minecraft, left, right, middle, false);
    if (active) SliderSkin::drawTrack(minecraft, left, left + thumbX + ThumbWidth / 2, middle, true);
    for (int i = 0; i < steps; ++i) {
        const int markX = mark(trackWidth, i, steps);
        if (showsMark(markX, thumbX)) SliderSkin::drawMark(minecraft, left + markX, middle, active && markX < thumbX);
    }
    SliderSkin::drawKnob(
        minecraft, {left + thumbX, middle - ThumbHeight / 2, ThumbWidth, ThumbHeight}, true,
        state == ControlState::Pressed ? ControlState::Hovered : state
    );
}

void SliderRow::press(Minecraft* minecraft) {
    GuiControl::press(minecraft);
    lastStep = getStep();
    followPointer();
}

void SliderRow::release(Minecraft* minecraft) {
    if (held) followPointer();
    GuiControl::release(minecraft);
    if (steps == 0) return;
    const int step = getStep();
    setStep(step);
    if (step != lastStep && onChange) onChange();
}

void SliderRow::tick(Minecraft*) {
    if (held) followPointer();
}

void SliderRow::followPointer() {
    const float last = share;
    share = shareAt(x + inset, width - 2 * inset, Gui::scale.pixelAt(Mouse::getX()));
    if (steps == 0 && share != last && onChange) onChange();
}
