#pragma once

#include "../MenuScreen.h"
#include "../../components/CategoryColumn.h"
#include "../../components/PageList.h"
#include "../../components/buttons/IconButton.h"
#include "../../../../network/ServerBrowser.h"
#include "../../../../world/level/storage/LevelStorageSource.h"
#include <memory>

class LanServerRow;
class PlayRow;

// The worlds of the player and the servers: in one list with two sections, or on two tabs
class PlayScreen : public MenuScreen
{
public:
    enum Tab { Worlds, Servers, TabCount };

    // The tab is chosen when the screen has tabs
    explicit PlayScreen(Tab tab = Worlds);

    void init() override;
    void setupPositions() override;
    void tick() override;
    void removed() override;

protected:
    void close() override;

private:
    bool hasTabs() const;
    void switchView();
    void choose(Tab tab);

    // Makes the rows anew; the screen can be in use
    void rebuild();
    void addServers();
    void addWorlds();
    void addRow(PlayRow* row);
    void updateLanServers();

    HeaderButton create, addServer;
    IconButton viewButton;
    CategoryColumn tabs;
    Tab chosenTab;

    LevelSummaryList worlds;
    int firstWorldIndex = 0; // in the order of the keys
    std::unique_ptr<ServerBrowser> servers;
    PageList rows;
    std::vector<LanServerRow*> lanRows; // owned by the list
    ServerList shownLanServers;
};
