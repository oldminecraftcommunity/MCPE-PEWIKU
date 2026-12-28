#include "PauseScreen.h"
#include "PlayerListItem.h"
#include "../options/OptionsScreen.h"
#include "../world/PlayersPage.h"
#include "../../Font.h"
#include "../../style/Colors.h"
#include "../../style/Frames.h"
#include "../../../Minecraft.h"
#include "../../../renderer/gles.h"
#include "../../../../locale/I18n.h"
#include "../../../../network/PortForwarding.h"

constexpr int OptionsRow = 1;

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
    players.endSpace = PauseScreenLayout::ListPadding - Frames::Border;
    list = &players;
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
    updatePlayers();
    updateNote();
}

void PauseScreen::setupPositions() {
    const auto place = [this](int notesHeight) {
        return PauseScreenLayout::calculate(
            width, height, (int)rows.size(), OptionsRow, (int)shownPlayers.size(), notesHeight,
            minecraft->options.guiSize < 0
        );
    };
    noteLines = font->wrapWords(note, (float)place(0).notes.w);
    layout = place((int)noteLines.size() * font->lineHeight);

    for (int row = 0; row < (int)rows.size(); ++row)
        rows[row]->setArea(row == OptionsRow ? layout.settings(row) : layout.button(row));
    thirdPerson.setArea(layout.thirdPerson);
    const IntRectangle& frame = layout.players;
    players.columns = layout.playerColumns;
    players.setArea({frame.x, frame.y + Frames::Border, frame.w, frame.h - 2 * Frames::Border});
    players.setupPositions();
}

bool PauseScreen::updatePlayers() {
    const WorldPlayers* world = minecraft->getWorldPlayers();
    if (!world) return false;
    std::vector<WorldPlayer> found = world->getPlayers();
    if (found == shownPlayers) return false;
    shownPlayers = std::move(found);
    players.clearAll();
    for (const WorldPlayer& player : shownPlayers) {
        PlayerListItem& row = players.addChild(new PlayerListItem(player.name, player.isSelf));
        row.active = PlayersPage::manages(*world, player);
        row.onClick = [this, id = player.id] { minecraft->setScreen(new OptionsScreen(true, id)); };
    }
    return true;
}

bool PauseScreen::updateNote() {
    const std::string text = describePortForwarding(minecraft->portForwarding->getStatus());
    if (text == note) return false;
    note = text;
    return true;
}

void PauseScreen::tick() {
    super::tick();
    const bool hasNewPlayers = !hasPress() && updatePlayers();
    if (updateNote() || hasNewPlayers) setupPositions();
}

void PauseScreen::render(int xm, int ym, float a) {
    fill(0, 0, width, height, Colors::MenuShade);
    glEnable2(GL_BLEND);
    glBlendFunc2(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    glColor4f2(1, 1, 1, 0.75f);
    Frames::draw(minecraft, Frames::Field, layout.players);
    glColor4f2(1, 1, 1, 1);
    super::render(xm, ym, a);

    const auto drawTitle = [this](const char* id, const IntRectangle& below) {
        const std::string title = font->cutToWidth(I18n::get(id), (float)below.w);
        drawCenteredString(font, title, below.x + below.w / 2, layout.titleY, Colors::White);
    };
    drawTitle("pauseScreen.header", layout.column);
    drawTitle("pauseScreen.players", layout.players);
    for (int i = 0; i < (int)noteLines.size(); ++i)
        drawString(font, noteLines[i], layout.notes.x, layout.notes.y + i * font->lineHeight, Colors::Hint);
}
