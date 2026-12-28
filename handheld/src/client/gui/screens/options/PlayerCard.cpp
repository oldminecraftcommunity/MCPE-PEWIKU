#include "PlayerCard.h"
#include "../../Font.h"
#include "../../components/ChoiceLayout.h"
#include "../../components/buttons/TextButton.h"
#include "../../components/rows/MarkRow.h"
#include "../../components/rows/ToggleRow.h"
#include "../../style/Colors.h"
#include "../../../../locale/I18n.h"

using PlayerCardLayout::Bottom;

PlayerCard::PlayerCard(Font& font, const WorldPlayers& players, const WorldPlayer& player, bool canMakeOperators)
    : font(font), modesCaption(I18n::get("createWorldScreen.gameMode")), actionsCaption(I18n::get("players.actions")) {
    addModes(players, player);
    addActions(players, player);
    if (player.isOldClient) {
        bottom = Bottom::Note;
        note = I18n::get("players.oldClient");
    } else if (canMakeOperators && !player.isSelf && !player.name.empty()) {
        addOperator(players, player);
    }
}

void PlayerCard::addModes(const WorldPlayers& players, const WorldPlayer& player) {
    static const struct {
        int gameType;
        const char* textId;
    } All[] = {
        {GameType::Undefined, "players.mode.world"},
        {GameType::Survival, "createWorldScreen.gameMode.survival"},
        {GameType::Creative, "createWorldScreen.gameMode.creative"},
    };
    const bool canSet = players.canSetGameType(player);
    for (const auto& mode : All) {
        MarkRow& row = addChild(new MarkRow(I18n::get(mode.textId)));
        row.chosen = mode.gameType == player.ownGameType;
        row.active = canSet;
        row.onClick = [this, gameType = mode.gameType] {
            if (onGameType) onGameType(gameType);
        };
        modes.push_back(&row);
    }
}

TextButton& PlayerCard::addButton(const char* textId, PlayerAction action) {
    const bool isHarsh = action == PlayerAction::Ban || action == PlayerAction::Delete;
    TextButton& button = addChild(new TextButton(I18n::get(textId), isHarsh ? ButtonColor::Red : ButtonColor::Grey));
    button.onClick = [this, action] {
        if (onAction) onAction(action);
    };
    return button;
}

void PlayerCard::addActions(const WorldPlayers& players, const WorldPlayer& player) {
    if (players.can(PlayerAction::ClearInventory, player))
        actionRows.push_back({&addButton("players.action.clear", PlayerAction::ClearInventory)});

    std::vector<TextButton*> others;
    static const struct {
        PlayerAction action;
        const char* textId;
    } All[] = {
        {PlayerAction::Kill, "players.action.kill"},        {PlayerAction::Kick, "players.action.kick"},
        {PlayerAction::Ban, "players.action.ban"},          {PlayerAction::Unban, "players.unban"},
        {PlayerAction::Delete, "createWorldScreen.delete"},
    };
    for (const auto& action : All)
        if (players.can(action.action, player)) others.push_back(&addButton(action.textId, action.action));
    if (!others.empty()) actionRows.push_back(others);
}

void PlayerCard::addOperator(const WorldPlayers& players, const WorldPlayer& player) {
    const bool isOperator = player.isMadeOperator();
    const PlayerAction change = isOperator ? PlayerAction::TakeOperator : PlayerAction::MakeOperator;
    bottom = Bottom::Operator;
    operatorSwitch = &addChild(new ToggleRow(I18n::get("players.operator"), isOperator));
    operatorSwitch->leftInset = operatorSwitch->rightInset = MarkRow::Inset;
    operatorSwitch->onClick = [this, change] {
        if (onAction) onAction(change);
    };
    // Only for a nick that has a password
    if (!players.can(PlayerAction::ForgetPassword, player)) return;
    bottom = Bottom::OperatorAndButton;
    forgetPassword = &addButton("players.action.forgetPassword", PlayerAction::ForgetPassword);
}

void PlayerCard::setupPositions() {
    noteLines = font.wrapWords(note, (float)(width - 2 * PlayerCardLayout::Padding));
    layout = PlayerCardLayout::calculate(
        x, y, width, (int)modes.size(), (int)actionRows.size(), bottom, (int)noteLines.size()
    );
    height = layout.height;
    for (size_t i = 0; i < modes.size(); ++i)
        modes[i]->setArea(layout.mode((int)i));
    for (size_t row = 0; row < actionRows.size(); ++row) {
        std::vector<int> widths;
        for (const TextButton* button : actionRows[row])
            widths.push_back(font.width(button->msg));
        const IntRectangle area = layout.actionRow((int)row);
        const auto parts = ChoiceLayout::split(area.x, area.w, widths, PlayerCardLayout::Gap);
        for (size_t i = 0; i < parts.size(); ++i)
            actionRows[row][i]->setArea(IntRectangle(parts[i].x, area.y, parts[i].width, area.h));
    }
    if (operatorSwitch) operatorSwitch->setArea(layout.operatorSwitch);
    if (forgetPassword) forgetPassword->setArea(layout.operatorButton);
}

void PlayerCard::render(Minecraft* minecraft, int xm, int ym) {
    constexpr int CaptionSpace = PlayerCardLayout::CaptionHeight + PlayerCardLayout::Gap;
    drawString(&font, modesCaption, layout.modes.x, layout.modes.y - CaptionSpace, Colors::Soft);
    if (!actionRows.empty())
        drawString(&font, actionsCaption, layout.actions.x, layout.actions.y - CaptionSpace, Colors::Soft);
    int noteY = layout.note.y;
    for (const std::string& line : noteLines) {
        drawString(&font, line, layout.note.x, noteY, Colors::Text);
        noteY += PlayerCardLayout::NoteLineHeight;
    }
    GuiElementContainer::render(minecraft, xm, ym);
}
