#include "Slider.h"
#include "SliderLayout.h"
#include "../style/Sheet.h"
#include "../Gui.h"
#include "../../Minecraft.h"
#include "../../renderer/Textures.h"
#include "../../renderer/gles.h"
#include "../../../platform/input/Mouse.h"
#include <algorithm>

Slider::Slider(Minecraft* minecraft, const Options::Option* option, float minimum, float maximum)
    : GuiControl(100, 20), option(option), minimum(minimum), maximum(maximum) {
    percentage = SliderLayout::clamp((minecraft->options.getProgressValue(option) - minimum) / (maximum - minimum));
}

Slider::Slider(Minecraft* minecraft, const Options::Option* option, const std::vector<int>& steps)
    : GuiControl(100, 20), option(option), steps(steps) {
    showStep(minecraft);
}

void Slider::render(Minecraft* minecraft, int, int) {
    const ControlState state = getControlState(active, held, selected);
    fill(x + 5, y + 7, x + width - 5, y + 10, tintColor(0xff707070, state));
    if (!steps.empty()) {
        const int spacing = (width - 10) / int(steps.size() - 1);
        for (int i = 0; i < int(steps.size()); ++i) {
            const int left = x + 4 + i * spacing;
            fill(left, y + 5, left + 4, y + 12, tintColor(0xff909090, state));
        }
    }
    minecraft->textures->loadAndBindTexture(Sheets::Touch.name);
    const float left = float(x + SliderLayout::thumb(width, percentage));
    const float inset = held ? 0.5f : 0.f;
    drawInState(state, [&] { blit(left + inset, y + inset, 225, 125, 11 - 2 * inset, 17 - 2 * inset, 11, 17); });
}

void Slider::press(Minecraft* minecraft) {
    GuiControl::press(minecraft);
    followPointer(minecraft);
}

void Slider::release(Minecraft* minecraft) {
    GuiControl::release(minecraft);
    followPointer(minecraft);
    snapToStep(minecraft);
}

void Slider::tick(Minecraft* minecraft) {
    if (held) followPointer(minecraft);
    // The host can change it too
    else if (!steps.empty())
        showStep(minecraft);
}

void Slider::showStep(Minecraft* minecraft) {
    const auto current = std::find(steps.begin(), steps.end(), minecraft->options.getIntValue(option));
    if (current != steps.end()) percentage = float(current - steps.begin()) / (steps.size() - 1);
}

void Slider::followPointer(Minecraft* minecraft) {
    percentage = SliderLayout::percentage(x, width, Gui::scale.pixelAt(Mouse::getX()));
    if (!steps.empty()) return;
    const float value = minimum + percentage * (maximum - minimum);
    if (minecraft->options.getProgressValue(option) != value) minecraft->options.set(option, value);
}

void Slider::snapToStep(Minecraft* minecraft) {
    if (steps.empty()) return;
    const int step = SliderLayout::nearestStep(percentage, int(steps.size()));
    percentage = float(step) / (steps.size() - 1);
    if (minecraft->options.getIntValue(option) != steps[step]) minecraft->options.set(option, steps[step]);
}
