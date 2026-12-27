#pragma once

#include "PauseScreenLayout.h"
#include "../../Screen.h"
#include "../../components/ScrollList.h"
#include "../../components/buttons/IconButton.h"
#include "../../components/buttons/TextButton.h"
#include "../../../../world/settings/WorldPlayers.h"
#include <string>

class PauseScreen : public Screen
{
    using super = Screen;

public:
    PauseScreen();

    void init() override;
    void setupPositions() override;
    void tick() override;
    void render(int xm, int ym, float a) override;

private:
    // True when something has changed
    bool updatePlayers();
    bool updateNote();

    TextButton back, options, quit;
    TextButton quitAndCopy; // for guests
    IconButton thirdPerson;
    std::vector<TextButton*> rows;
    ScrollList players;
    std::vector<WorldPlayer> shownPlayers;
    std::string note; // under the players: the router's answer about the port of this world
    std::vector<std::string> noteLines;
    PauseScreenLayout::Layout layout = {};
};
