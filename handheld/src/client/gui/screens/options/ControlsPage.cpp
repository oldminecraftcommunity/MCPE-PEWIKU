#include "ControlsPage.h"
#include "../PageScreen.h"
#include "../../components/rows/SectionTitle.h"
#include "../../../Minecraft.h"

using Option = Options::Option;

ControlsPage::ControlsPage(PageScreen& screen) : OptionsPage(screen, "options.category.input") {
    addReset(OptionsReset::Page::Controls, "options.reset.controls");
    build();
}

void ControlsPage::build() {
    rows.clearAll();
    hasTouchscreen = minecraft.useTouchscreen();
    if (hasTouchscreen) {
        addSection("options.group.touchButtons");
        for (const Option* option :
             {&Option::WALK_CONTROL, &Option::TOUCH_BUTTON_SIZE, &Option::SWAP_JUMP_SNEAK, &Option::LEFT_HANDED,
              &Option::DESTROY_VIBRATION})
            add(*option);
    }
    addSection("options.group.camera", hasTouchscreen ? SectionTitle::AfterOptions : 0);
    add(Option::SENSITIVITY);
    add(Option::INVERT_MOUSE);

    if (!hasTouchscreen && minecraft.options.hideOption(&Option::USE_TOUCHSCREEN)) return;
    addSection("options.group.touchscreen", SectionTitle::AfterOptions);
    add(Option::USE_TOUCHSCREEN);
    if (!hasTouchscreen) return;
    add(Option::USE_TOUCH_JOYPAD);
    add(Option::PIXELS_PER_MILLIMETER);
}

void ControlsPage::tick() {
    OptionsPage::tick();
    if (minecraft.useTouchscreen() == hasTouchscreen) return;
    build();
    screen.pageChanged();
}
