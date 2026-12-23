#pragma once

#include "../../IntRectangle.h"
#include "../../Screen.h"
#include "../../components/ScrollList.h"
#include "../../components/buttons/IconButton.h"
#include "../../components/buttons/TextButton.h"
#include "../../../../world/level/LevelListener.h"

class PauseScreen : public Screen, private LevelListener
{
    using super = Screen;

public:
    PauseScreen();
    ~PauseScreen() override;

    void init() override;
    void setupPositions() override;
    void tick() override;
    void render(int xm, int ym, float a) override;

private:
    void entityAdded(Entity* entity) override;
    void entityRemoved(Entity* entity) override;
    void rebuildPlayerList();

    TextButton back, options, quit;
    TextButton quitAndCopy; // for guests
    IconButton thirdPerson;
    std::vector<TextButton*> rows;
    ScrollList players;
    int titleY = 0;
    bool playersChanged = true;
    // Under the player list: the router's answer about the port of this world
    bool showsForwarding = false;
    IntRectangle forwardingArea;
};
