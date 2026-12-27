#include "PlayScreen.h"
#include "AddServerScreen.h"
#include "CreateWorldScreen.h"
#include "ServerRows.h"
#include "WorldRow.h"
#include "../../components/TextRow.h"
#include "../../components/rows/SectionTitle.h"
#include "../../style/Colors.h"
#include "../../../Minecraft.h"
#include "../../../../locale/I18n.h"
#include <algorithm>

constexpr int RowGap = 3;

PlayScreen::PlayScreen(Tab tab)
    : MenuScreen("playscreen.header.local"),
      create("playscreen.create", ButtonColor::Green),
      addServer("playscreen.add", ButtonColor::Green),
      viewButton(Icons::Tabs, HeaderButton::Height, HeaderButton::Height),
      chosenTab(tab) {
    create.onClick = [this] { minecraft->setScreen(new CreateWorldScreen()); };
    addServer.onClick = [this] { minecraft->setScreen(new AddServerScreen()); };
    viewButton.onClick = [this] { switchView(); };
    tabs.add(Icons::World, [this] { choose(Worlds); });
    tabs.add(Icons::Network, [this] { choose(Servers); });

    header.right = {&create, &addServer, &viewButton};
    rows.gap = RowGap;
    list = &rows;
}

void PlayScreen::init() {
    worlds = SavedWorlds::find(*minecraft);
    minecraft->raknetInstance->clearServerList();
    minecraft->locateMultiplayer();
    servers.reset(new ServerBrowser(*minecraft->raknetInstance, minecraft->externalServers.getServers()));
    rebuild();
    // The keys start from the last played world
    tabIndex = firstWorldIndex;
}

void PlayScreen::removed() {
    // Joining a server has already ended the search
    if (minecraft->isLookingForMultiplayer) minecraft->cancelLocateMultiplayer();
}

void PlayScreen::close() {
    minecraft->screenChooser.setScreen(SCREEN_STARTMENU);
}

bool PlayScreen::hasTabs() const {
    return minecraft->options.playScreenTabs;
}

void PlayScreen::switchView() {
    minecraft->options.playScreenTabs = !hasTabs();
    minecraft->options.save();
    rows.scrollToStart();
    rebuild();
}

void PlayScreen::choose(Tab tab) {
    chosenTab = tab;
    rows.scrollToStart();
    rebuild();
}

void PlayScreen::rebuild() {
    const bool isWalking = isReachedByKeys();
    tabOrder.clear();
    lanRows.clear();
    rows.clearAll();
    shownLanServers = servers->getLanServers();

    const bool showsWorlds = !hasTabs() || chosenTab == Worlds;
    const bool showsServers = !hasTabs() || chosenTab == Servers;
    if (showsServers) addServers();
    if (showsWorlds) addWorlds();

    header.setTitle(!hasTabs() ? "playscreen.header.local" : showsWorlds ? "playscreen.worlds" : "playscreen.servers");
    create.visible = showsWorlds;
    addServer.visible = !showsWorlds;
    // The button shows the view that it leads to
    viewButton.icon = hasTabs() ? Icons::List : Icons::Tabs;
    tabs.choose(chosenTab);
    tabs.setBadge(Servers, (int)shownLanServers.size());
    buttons = {&back, &create, &addServer, &viewButton};
    if (hasTabs()) buttons.push_back(&tabs);

    tabOrder.push_back(showsWorlds ? &create : &addServer);
    tabOrder.push_back(&viewButton);
    if (hasTabs()) tabs.collectControls(tabOrder);
    tabOrder.push_back(&back);
    setupPositions();
    if (isWalking) selectFirstControl();
}

void PlayScreen::addServers() {
    if (!hasTabs()) {
        auto* add = new HeaderButton("playscreen.add");
        add->onClick = addServer.onClick;
        rows.addChild(new SectionTitle(I18n::get("playscreen.servers"), SectionTitle::WithButton))
            .setButton(*font, add);
        tabOrder.push_back(add);
    }
    for (const ServerBrowser::SavedServer& saved : servers->getSavedServers())
        addRow(new SavedServerRow(minecraft, *servers, saved));
    for (const PingedCompatibleServer& server : shownLanServers) {
        lanRows.push_back(new LanServerRow(minecraft, server));
        addRow(lanRows.back());
    }
    if (hasTabs() && servers->getSavedServers().empty() && shownLanServers.empty())
        rows.addChild(new TextRow(*font, I18n::get("playscreen.noServers"), Colors::Hint));
}

void PlayScreen::addWorlds() {
    if (!hasTabs()) rows.addChild(new SectionTitle(I18n::get("playscreen.worlds"), SectionTitle::AfterPlates));
    firstWorldIndex = (int)tabOrder.size();
    for (const LevelSummary& world : worlds)
        addRow(new WorldRow(minecraft, world));
    if (worlds.empty()) rows.addChild(new TextRow(*font, I18n::get("playscreen.noWorlds"), Colors::Hint));
}

void PlayScreen::addRow(PlayRow* row) {
    rows.addChild(row);
    tabOrder.push_back(row);
    if (IconButton* detail = row->getDetail()) tabOrder.push_back(detail);
}

void PlayScreen::setupPositions() {
    MenuScreen::setupPositions();
    const auto page =
        PageLayout::calculate(width, height, hasTabs(), hasTabs() ? PageLayout::BesideColumn : PageLayout::Worlds);
    tabs.setArea(page.column);
    tabs.setupPositions();
    rows.place(page);
}

void PlayScreen::tick() {
    servers->tick();
    if (!hasPress()) updateLanServers();
    MenuScreen::tick();
}

void PlayScreen::updateLanServers() {
    const ServerList found = servers->getLanServers();
    const bool isSame =
        found.size() == shownLanServers.size() &&
        std::equal(
            found.begin(), found.end(), shownLanServers.begin(),
            [](const PingedCompatibleServer& a, const PingedCompatibleServer& b) { return a.address == b.address; }
        );
    if (!isSame) {
        rebuild();
        return;
    }
    for (size_t i = 0; i < lanRows.size(); ++i)
        lanRows[i]->server = found[i];
}
