#include "PlayScreen.h"
#include "AddServerScreen.h"
#include "CreateWorldScreen.h"
#include "ServerRows.h"
#include "WorldRow.h"
#include "../SidebarLayout.h"
#include "../../components/LabeledRow.h"
#include "../../components/TextRow.h"
#include "../../components/form/FormLayout.h"
#include "../../style/GuiColors.h"
#include "../../../Minecraft.h"
#include "../../../../locale/I18n.h"
#include <algorithm>

constexpr int ColumnWidth = 340, SideMargin = 8, RowGap = 3;

PlayScreen::PlayScreen(Tab tab)
    : MenuScreen("playscreen.header.local"),
      create("playscreen.create", ButtonColor::Green),
      addServer("playscreen.add", ButtonColor::Green),
      viewButton(Icons::Tabs, HeaderButton::Height, HeaderButton::Height),
      worldsTab(Icons::Worlds),
      serversTab(Icons::Antenna),
      chosenTab(tab) {
    create.onClick = [this] { minecraft->setScreen(new CreateWorldScreen()); };
    addServer.onClick = [this] { minecraft->setScreen(new AddServerScreen()); };
    viewButton.onClick = [this] { switchView(); };
    worldsTab.onClick = [this] { choose(Worlds); };
    serversTab.onClick = [this] { choose(Servers); };

    addHeaderButton(create);
    addHeaderButton(addServer);
    addHeaderButton(viewButton);
    buttons.push_back(&worldsTab);
    buttons.push_back(&serversTab);

    rows.endSpace = FormLayout::EndSpace;
    rows.gap = RowGap;
    list = &rows;
}

void PlayScreen::init() {
    LevelSummaryList levels;
    minecraft->getLevelSource()->getLevelList(levels);
    for (const LevelSummary& level : levels)
        if (!LevelStorageSource::isTempLevelId(level.id)) worlds.push_back(level);
    std::sort(worlds.begin(), worlds.end());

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
    viewButton.icon = hasTabs() ? Icons::Sections : Icons::Tabs;
    worldsTab.visible = serversTab.visible = hasTabs();
    worldsTab.chosen = showsWorlds;
    serversTab.chosen = showsServers;
    serversTab.count = (int)shownLanServers.size();

    tabOrder.push_back(showsWorlds ? &create : &addServer);
    tabOrder.push_back(&viewButton);
    if (hasTabs()) tabOrder.insert(tabOrder.end(), {&worldsTab, &serversTab});
    tabOrder.push_back(&back);
    setupPositions();
    if (isWalking) selectFirstControl();
}

void PlayScreen::addServers() {
    if (!hasTabs()) {
        auto* add = new HeaderButton("playscreen.add");
        add->translate(*font);
        add->onClick = addServer.onClick;
        rows.addChild(new LabeledRow(I18n::get("playscreen.servers"), GuiColors::Label, add));
        tabOrder.push_back(add);
    }
    for (const ServerBrowser::SavedServer& saved : servers->getSavedServers())
        addRow(new SavedServerRow(minecraft, *servers, saved));
    for (const PingedCompatibleServer& server : shownLanServers) {
        lanRows.push_back(new LanServerRow(minecraft, server));
        addRow(lanRows.back());
    }
    if (hasTabs() && servers->getSavedServers().empty() && shownLanServers.empty())
        rows.addChild(new TextRow(*font, I18n::get("playscreen.noServers"), GuiColors::Hint));
}

void PlayScreen::addWorlds() {
    if (!hasTabs()) rows.addChild(new TextRow(*font, I18n::get("playscreen.worlds"), GuiColors::Label));
    firstWorldIndex = (int)tabOrder.size();
    for (const LevelSummary& world : worlds)
        addRow(new WorldRow(minecraft, world));
    if (worlds.empty()) rows.addChild(new TextRow(*font, I18n::get("playscreen.noWorlds"), GuiColors::Hint));
}

void PlayScreen::addRow(PlayRow* row) {
    rows.addChild(row);
    tabOrder.push_back(row);
    if (IconButton* detail = row->getDetail()) tabOrder.push_back(detail);
}

void PlayScreen::setupPositions() {
    MenuScreen::setupPositions();
    const int left = hasTabs() ? SidebarLayout::Width : 0;
    const auto sidebar = SidebarLayout::calculate(width, height, HeaderBar::Height, TabCount);
    worldsTab.setArea(sidebar.button(Worlds));
    serversTab.setArea(sidebar.button(Servers));
    rows.setArea(FormLayout::placeList(left, width - left, HeaderBar::Height, height, ColumnWidth, SideMargin));
    rows.setupPositions();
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

void PlayScreen::renderBackdrop() {
    MenuScreen::renderBackdrop();
    if (hasTabs()) fill(0, 0, SidebarLayout::Width, height, GuiColors::Sidebar);
}
