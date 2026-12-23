#pragma once

#include "PlayTabButton.h"
#include "../MenuScreen.h"
#include "../../components/ScrollList.h"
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
    void renderBackdrop() override;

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
    PlayTabButton worldsTab, serversTab;
    Tab chosenTab;

    LevelSummaryList worlds;
    int firstWorldIndex = 0; // in the order of the keys
    std::unique_ptr<ServerBrowser> servers;
    ScrollList rows;
    std::vector<LanServerRow*> lanRows; // owned by the list
    ServerList shownLanServers;
};
