#include "OptionsScreen.h"
#include "ControlsPage.h"
#include "GraphicsPage.h"
#include "../world/PlayersPage.h"
#include "../world/WorldPage.h"
#include "../../style/Colors.h"
#include "../../../Minecraft.h"

using Option = Options::Option;

OptionsScreen::OptionsScreen(bool fromPause, std::optional<int> playerId)
    : PageScreen("options.title", PageLayout::BesideColumn), fromPause(fromPause), playerId(playerId) {}

void OptionsScreen::init() {
    WorldSettings* world = fromPause ? minecraft->getWorldSettings() : nullptr;
    WorldPlayers* players = fromPause ? minecraft->getWorldPlayers() : nullptr;
    if (world && players)
        addCategory(NewIcons::World, [=, this] { return std::make_shared<WorldPage>(*this, *world, *players); });
    addCategory(NewIcons::Graphics, [this] { return std::make_shared<GraphicsPage>(*this); });
    addCategory(NewIcons::Controls, [this] { return std::make_shared<ControlsPage>(*this); });
    addCategory(NewIcons::Sound, [this] {
        auto page = std::make_shared<OptionsPage>(*this, "options.category.audio");
        page->add(Option::SOUND);
        page->add(Option::MUSIC);
        return page;
    });
    addCategory(NewIcons::Network, [this] {
        auto page = std::make_shared<OptionsPage>(*this, "options.category.network");
        // In a game the other players already know the name
        if (!fromPause) page->add(Option::NAME);
        page->add(Option::SERVER_VISIBLE);
        page->add(Option::UPNP);
        return page;
    });

    if (players && playerId)
        open(std::make_shared<PlayersPage>(*this, *world, *players, playerId));
    else
        choose(0);
}

void OptionsScreen::addCategory(const Icon& icon, const MakePage& makePage) {
    const int index = (int)categories.size();
    column.add(icon, [this, index] { choose(index); });
    categories.push_back(makePage);
}

void OptionsScreen::choose(int category) {
    column.choose(category);
    replace(categories[category]());
}

void OptionsScreen::renderBackdrop() {
    if (fromPause)
        fill(0, 0, width, height, Colors::MenuShade);
    else
        PageScreen::renderBackdrop();
}

void OptionsScreen::keyPressed(int key) {
    const int count = (int)categories.size();
    if (hasPress()) return; // a control in use keeps its category
    if (key == minecraft->options.keyMenuNext.key)
        choose((column.getChosen() + 1) % count);
    else if (key == minecraft->options.keyMenuPrevious.key)
        choose((column.getChosen() + count - 1) % count);
    else
        PageScreen::keyPressed(key);
}

void OptionsScreen::close() {
    minecraft->screenChooser.setScreen(fromPause ? SCREEN_PAUSE : SCREEN_STARTMENU);
}
