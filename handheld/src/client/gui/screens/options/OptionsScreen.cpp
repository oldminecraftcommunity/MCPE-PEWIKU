#include "OptionsScreen.h"
#include "OptionsGroup.h"
#include "../SidebarLayout.h"
#include "../../components/ScrollList.h"
#include "../../components/buttons/IconButton.h"
#include "../../style/GuiColors.h"
#include "../../../Minecraft.h"
#include "../../../../AppPlatform.h"

using Option = Options::Option;

OptionsScreen::OptionsScreen(bool fromPause) : MenuScreen("options.title"), fromPause(fromPause) {}

OptionsScreen::~OptionsScreen() = default;

void OptionsScreen::init() {
    ScrollList& game = addCategory(Icons::GameOptions);
    OptionsGroup& player = game.addChild(new OptionsGroup("options.group.game"));
    // Other players already know the name
    if (!fromPause) player.add(minecraft, &Option::NAME);
    player.add(minecraft, &Option::SOUND)
        .add(minecraft, &Option::MUSIC)
        .add(minecraft, &Option::DIFFICULTY)
        .add(minecraft, &Option::THIRD_PERSON)
        .add(minecraft, &Option::SERVER_VISIBLE)
        .add(minecraft, &Option::UPNP);

    ScrollList& controls = addCategory(Icons::ControlOptions);
    controls.addChild(new OptionsGroup("options.group.input"))
        .add(minecraft, &Option::SENSITIVITY)
        .add(minecraft, &Option::INVERT_MOUSE)
        .add(minecraft, &Option::USE_TOUCHSCREEN)
        .add(minecraft, &Option::LEFT_HANDED)
        .add(minecraft, &Option::USE_TOUCH_JOYPAD)
        .add(minecraft, &Option::DPAD_SCALE)
        .add(minecraft, &Option::PIXELS_PER_MILLIMETER);
    if (minecraft->platform()->supportsVibration())
        controls.addChild(new OptionsGroup("options.group.feedback")).add(minecraft, &Option::DESTROY_VIBRATION);

    ScrollList& graphics = addCategory(Icons::GraphicsOptions);
    graphics.addChild(new OptionsGroup("options.group.graphics"))
        .add(minecraft, &Option::GAMMA)
        .add(minecraft, &Option::RENDER_DISTANCE)
        .add(minecraft, &Option::VIEW_BOBBING)
        .add(minecraft, &Option::GRAPHICS)
        .add(minecraft, &Option::FANCY_SKIES)
        .add(minecraft, &Option::ANIMATE_TEXTURES)
        .add(minecraft, &Option::OUTLINE_SELECTION)
        .add(minecraft, &Option::FOV)
        .add(minecraft, &Option::GUI_SIZE);
    graphics.addChild(new OptionsGroup("options.group.graphics.experimental")).add(minecraft, &Option::HIDE_GUI);

    choose(0);
}

ScrollList& OptionsScreen::addCategory(const Icon& icon) {
    const int index = (int)categories.size();
    categories.emplace_back();
    Category& category = categories.back();
    category.button.reset(new IconButton(icon));
    category.button->onClick = [this, index] { choose(index); };
    category.options.reset(new ScrollList());
    buttons.push_back(category.button.get());
    return *category.options;
}

void OptionsScreen::choose(int index) {
    categories[chosenCategory].button->chosen = false;
    chosenCategory = index;
    categories[index].button->chosen = true;
    list = categories[index].options.get();
}

void OptionsScreen::setupPositions() {
    MenuScreen::setupPositions();
    const auto layout = SidebarLayout::calculate(width, height, HeaderBar::Height, (int)categories.size());
    for (int i = 0; i < (int)categories.size(); ++i) {
        categories[i].button->setArea(layout.button(i));
        categories[i].options->setArea(layout.list);
        categories[i].options->setupPositions();
    }
}

void OptionsScreen::renderBackdrop() {
    if (fromPause)
        fill(0, 0, width, height, GuiColors::Dim);
    else
        MenuScreen::renderBackdrop();
    fill(0, 0, SidebarLayout::Width, height, GuiColors::Sidebar);
}

void OptionsScreen::keyPressed(int key) {
    const int count = (int)categories.size();
    if (hasPress()) return; // a control in use keeps its category
    if (key == minecraft->options.keyMenuNext.key)
        choose((chosenCategory + 1) % count);
    else if (key == minecraft->options.keyMenuPrevious.key)
        choose((chosenCategory + count - 1) % count);
    else
        MenuScreen::keyPressed(key);
}

void OptionsScreen::close() {
    minecraft->screenChooser.setScreen(fromPause ? SCREEN_PAUSE : SCREEN_STARTMENU);
}
