#include "OptionsReset.h"

#include <cmath>

using Option = Options::Option;

namespace {

const std::vector<const Option*> GraphicsPage = {
    &Option::RENDER_DISTANCE,
    &Option::GAMMA,
    &Option::FOV,
    &Option::VIEW_BOBBING,
    &Option::GRAPHICS,
    &Option::FANCY_SKIES,
    &Option::ANIMATE_TEXTURES,
    &Option::WATER_RIPPLES,
    &Option::GROUND_BLENDING,
    &Option::SUNSET_LIGHT,
    &Option::HELD_LIGHT,
    &Option::SOFT_MOB_SHADOWS,
    &Option::CLOUD_SHADOWS,
    &Option::SMOOTHING,
    &Option::GUI_SIZE,
    &Option::HOTBAR_LINES,
    &Option::OUTLINE_SELECTION,
    &Option::THIRD_PERSON,
    &Option::HIDE_GUI,
};
const std::vector<const Option*> ControlsPage = {
    &Option::WALK_CONTROL,      &Option::TOUCH_BUTTON_SIZE,     &Option::SWAP_JUMP_SNEAK, &Option::LEFT_HANDED,
    &Option::DESTROY_VIBRATION, &Option::SENSITIVITY,           &Option::INVERT_MOUSE,    &Option::USE_TOUCHSCREEN,
    &Option::USE_TOUCH_JOYPAD,  &Option::PIXELS_PER_MILLIMETER,
};

} // namespace

OptionsReset::OptionsReset(Options& options, Page page) : options(options), page(page) {
    usual.minecraft = options.minecraft;
    usual.initDefaultValues();
}

bool OptionsReset::isUsual(const Option& option) {
    if (option.isBoolean()) return options.getBooleanValue(&option) == usual.getBooleanValue(&option);
    if (option.isProgress()) {
        // The file keeps only six digits
        const float range = options.getProgrssMax(&option) - options.getProgrssMin(&option);
        return std::abs(options.getProgressValue(&option) - usual.getProgressValue(&option)) < range / 1000;
    }
    return options.getIntValue(&option) == usual.getIntValue(&option);
}

std::vector<const Option*> OptionsReset::getChanges() {
    std::vector<const Option*> changes;
    for (const Option* option : page == Page::Graphics ? GraphicsPage : ControlsPage)
        if (!options.hideOption(option) && options.canModify(option) && !isUsual(*option)) changes.push_back(option);
    return changes;
}

void OptionsReset::apply() {
    for (const Option* option : getChanges()) {
        if (option->isBoolean())
            options.toggle(option, 1);
        else if (option->isProgress())
            options.set(option, usual.getProgressValue(option));
        else
            options.set(option, usual.getIntValue(option));
    }
}
