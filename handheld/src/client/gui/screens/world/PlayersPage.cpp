#include "PlayersPage.h"
#include "PasswordWindow.h"
#include "WorldRows.h"
#include "../PageScreen.h"
#include "../options/PlayerCard.h"
#include "../play/PlayListText.h"
#include "../../Font.h"
#include "../../components/TextField.h"
#include "../../components/buttons/TextButton.h"
#include "../../components/rows/FoldingGroup.h"
#include "../../components/rows/RowWithButton.h"
#include "../../components/rows/SectionTitle.h"
#include "../../components/rows/ValueRow.h"
#include "../../style/Colors.h"
#include "../../../../locale/I18n.h"
#include "../../../../platform/time.h"
#include "../../../../util/StringUtils.h"
#include <algorithm>
#include <chrono>
#include <utility>

constexpr int FaceInset = 6;

PlayersPage::PlayersPage(PageScreen& screen, WorldSettings& world, WorldPlayers& players, std::optional<int> opened)
    : Page(screen, "players.header"),
      world(world),
      players(players),
      isPlayed(players.getMaxPlayers() > 0),
      shown(getLists()),
      opened(opened),
      scrollsToOpened(opened.has_value()) {
    build();
}

bool PlayersPage::manages(const WorldPlayers& players, const WorldPlayer& player) {
    return players.canSetGameType(player) || players.can(PlayerAction::ClearInventory, player) ||
           players.can(PlayerAction::Ban, player);
}

PlayersPage::Lists PlayersPage::getLists() const {
    Lists lists = {players.getPlayers(), players.getAwayPlayers(), players.getBans()};
    // The one who manages the others stands above them
    if (world.canEdit()) std::ranges::stable_partition(lists.players, &WorldPlayer::isSelf);
    return lists;
}

void PlayersPage::build() {
    rows.clearAll();
    cards.clear();
    bannedName = nullptr;

    bool isFirst = true, isAfterValue = false;
    const auto addTitle = [&](const char* textId, size_t count) {
        const int above = isFirst ? 0 : isAfterValue ? SectionTitle::AfterOptions : SectionTitle::AfterPlates;
        SectionTitle& title = rows.addChild(new SectionTitle(I18n::get(textId), above));
        if (count > 0) title.setValue(std::to_string(count));
        isFirst = isAfterValue = false;
    };
    const auto addPlayers = [&](const std::vector<WorldPlayer>& list) {
        for (const WorldPlayer& player : list) {
            const bool isManaged = manages(players, player);
            if (isManaged && (isFirst || isAfterValue)) addSpace(isFirst ? 1 : 3);
            addPlayer(player, isManaged);
            isFirst = false;
            isAfterValue = !isManaged;
        }
    };

    // Everyone is away from a closed world
    if (isPlayed && players.canBan()) addTitle("players.online", 0);
    addPlayers(shown.players);
    if (!shown.away.empty()) {
        addTitle("players.away", shown.away.size());
        addPlayers(shown.away);
    }
    if (players.canBan()) {
        addTitle("players.banned", shown.bans.size());
        addBans();
    }

    const std::string count = WorldText::countPlayers(players);
    isReadOnly = !world.canEdit();
    note = isReadOnly ? I18n::get("gui.readOnly") : isPlayed ? count : I18n::format("players.total", {count});
}

void PlayersPage::addPlayer(const WorldPlayer& player, bool isManaged) {
    const std::string name = WorldText::getName(player), value = WorldText::describe(player);
    if (!isManaged) {
        ValueRow& row = rows.addChild(new ValueRow(name, value, true));
        row.color = WorldText::getNameColor(player);
        row.leftInset = FaceInset;
        row.rightInset = PageLayout::OptionInset;
        return;
    }
    FoldingGroup& group = rows.addGroup(new FoldingGroup(name, value, true));
    group.setNameColor(WorldText::getNameColor(player));
    PlayerCard& card = group.add(new PlayerCard(font, players, player, world.canEditEntry()));
    card.onGameType = [this, id = player.id](int gameType) { players.setPlayerGameType(id, gameType); };
    card.onAction = [this, player](PlayerAction action) { act(action, player); };
    group.setOpen(opened == player.id);
    cards.push_back({player.id, &group});
}

void PlayersPage::act(PlayerAction action, const WorldPlayer& player) {
    isStale = true;
    const auto finish = [this, action, id = player.id] { players.act(action, id); };
    if (action == PlayerAction::MakeOperator && !world.hasPassword(HostPassword::Operator)) {
        askHostPassword(screen, world, HostPassword::Operator, finish);
        return;
    }
    const auto ask = [&](const char* questionId, const char* warningId, const char* answerId) {
        const std::string question = I18n::format(questionId, {WorldText::getName(player)});
        askQuestion(screen, question, I18n::get(warningId), I18n::get(answerId), ButtonColor::Red, finish);
    };
    if (action == PlayerAction::ForgetPassword)
        ask("players.forgetQuestion", "players.forgetWarning", "options.reset");
    else if (action == PlayerAction::Delete)
        ask("players.deleteQuestion", "players.deleteWarning", "createWorldScreen.delete");
    else
        finish();
}

void PlayersPage::addBans() {
    const std::string unban = I18n::get("players.unban"), ban = I18n::get("players.action.ban");
    const int buttonWidth = (std::max)(font.width(unban), font.width(ban)) + 14;
    constexpr RowWithButton::Spaces Spaces = {0, 4, 0, 4};

    for (const BannedPlayer& banned : shown.bans) {
        std::string date;
        if (banned.date.ok()) {
            const auto day = std::chrono::sys_days(banned.date).time_since_epoch();
            date = PlayListText::lastPlayed(getEpochTimeS(), std::chrono::seconds(day).count());
        }
        auto* row = new ValueRow(banned.name, date, true);
        row->color = Colors::Banned;
        row->leftInset = FaceInset;
        row->rightInset = 4;
        row->isValueSpare = true;
        auto* button = new TextButton(unban);
        button->onClick = [this, name = banned.name] { players.unban(name); };
        rows.addChild(new RowWithButton(row, button, buttonWidth, Spaces));
    }

    bannedName = new TextField();
    bannedName->hint = I18n::get("players.name");
    auto* button = new TextButton(ban, ButtonColor::Red);
    button->onClick = [this] {
        const std::string name = Util::stringTrim(bannedName->text);
        if (name.empty()) {
            screen.focusTextBox(bannedName);
            return;
        }
        players.ban(name);
        bannedName->text.clear();
    };
    rows.addChild(new RowWithButton(bannedName, button, buttonWidth, Spaces));
}

void PlayersPage::tick() {
    if (scrollsToOpened) {
        for (const Card& card : cards)
            if (card.group->isOpen()) rows.scrollTo(*card.group);
        scrollsToOpened = false;
    }
    // The box that is typed into stays
    if (bannedName && bannedName->focused) return;

    Lists now = getLists();
    if (!isStale && now == shown && isReadOnly == !world.canEdit()) return;

    shown = std::move(now);
    isStale = false;
    opened.reset();
    for (const Card& card : cards)
        if (card.group->isOpen()) opened = card.id;
    const std::string typed = bannedName ? bannedName->text : "";
    build();
    if (bannedName) bannedName->text = typed;
    screen.pageChanged();
}
