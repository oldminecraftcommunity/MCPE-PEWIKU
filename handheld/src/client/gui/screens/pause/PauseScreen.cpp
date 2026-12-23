#include "PauseScreen.h"
#include "PauseScreenLayout.h"
#include "PlayerListItem.h"
#include "../options/OptionsScreen.h"
#include "../../style/GuiColors.h"
#include "../../../Minecraft.h"
#include "../../../player/LocalPlayer.h"
#include "../../../../locale/I18n.h"
#include "../../../../network/PortForwarding.h"
#include "../../../../world/level/Level.h"

constexpr int OptionsRow = 1;
constexpr int ForwardingLines = 2;

PauseScreen::PauseScreen()
    : back(I18n::get("pauseScreen.back")),
      options(I18n::get("pauseScreen.options")),
      quit(I18n::get("pauseScreen.quit")),
      quitAndCopy(I18n::get("pauseScreen.quitAndCopy")),
      thirdPerson(Icons::Camera) {
    back.onClick = [this] { minecraft->setScreen(nullptr); };
    options.onClick = [this] { minecraft->setScreen(new OptionsScreen(true)); };
    quit.onClick = [this] { minecraft->leaveGame(); };
    quitAndCopy.onClick = [this] { minecraft->leaveGame(true); };
    thirdPerson.onClick = [this] {
        minecraft->options.toggle(&Options::Option::THIRD_PERSON, 1);
        thirdPerson.chosen = minecraft->options.thirdPersonView;
    };
    players.isFramed = true;
    list = &players;
}

PauseScreen::~PauseScreen() {
    if (minecraft && minecraft->level) minecraft->level->removeListener(this);
}

void PauseScreen::init() {
    rows = {&back, &options, &quit};
    tabOrder = {&back, &options, &thirdPerson, &quit};
    if (minecraft->isOnlineClient()) {
        rows.push_back(&quitAndCopy);
        tabOrder.push_back(&quitAndCopy);
    }
    buttons.assign(rows.begin(), rows.end());
    buttons.push_back(&thirdPerson);

    thirdPerson.chosen = minecraft->options.thirdPersonView;
    minecraft->level->addListener(this);
}

void PauseScreen::setupPositions() {
    auto layout = PauseScreenLayout::calculate(width, height, (int)rows.size(), OptionsRow);
    showsForwarding = minecraft->portForwarding->getStatus().state != PortForwardingStatus::Off;
    if (showsForwarding) forwardingArea = layout.takeLinesUnderPlayers(ForwardingLines, font->lineHeight);
    for (int row = 0; row < (int)rows.size(); ++row)
        rows[row]->setArea(row == OptionsRow ? layout.options(row) : layout.button(row));
    thirdPerson.setArea(layout.thirdPerson);
    titleY = layout.titleY;
    players.setArea(layout.players);
    players.setupPositions();
}

void PauseScreen::rebuildPlayerList() {
    players.clearAll();
    for (const Player* player : minecraft->level->players)
        players.addChild(new PlayerListItem(player->name, player == minecraft->player));
    players.setupPositions();
}

void PauseScreen::entityAdded(Entity* entity) {
    if (entity->isPlayer()) playersChanged = true;
}

void PauseScreen::entityRemoved(Entity* entity) {
    if (entity->isPlayer()) playersChanged = true;
}

void PauseScreen::tick() {
    super::tick();
    if ((minecraft->portForwarding->getStatus().state != PortForwardingStatus::Off) != showsForwarding)
        setupPositions();
    if (!playersChanged || !minecraft->level) return;
    playersChanged = false;
    rebuildPlayerList();
}

void PauseScreen::render(int xm, int ym, float a) {
    fill(0, 0, width, height, GuiColors::Dim);
    fill(players.x, players.y, players.x + players.width, players.y + players.height, GuiColors::Row);
    super::render(xm, ym, a);
    drawCenteredString(font, I18n::get("pauseScreen.header"), back.x + back.width / 2, titleY + 4, GuiColors::White);
    if (showsForwarding) {
        font->drawWordWrap(
            describePortForwarding(minecraft->portForwarding->getStatus()), (float)forwardingArea.x,
            (float)forwardingArea.y, (float)forwardingArea.w, GuiColors::Hint
        );
    }
}
