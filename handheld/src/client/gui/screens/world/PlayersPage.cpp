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
#include "../../components/rows/ValueRow.h"
#include "../../../../locale/I18n.h"
#include "../../../../platform/time.h"
#include "../../../../util/StringUtils.h"
#include <algorithm>
#include <chrono>

constexpr int FaceInset = 6;

PlayersPage::PlayersPage(PageScreen& screen, WorldSettings& world, WorldPlayers& players, std::optional<int> opened)
    : Page(screen, "players.header"),
      world(world),
      players(players),
      isPlayed(players.getMaxPlayers() > 0),
      opened(opened),
      scrollsToOpened(opened.has_value()) {
    update();
}

bool PlayersPage::manages(const WorldPlayers& players, const WorldPlayer& player) {
    return players.canSetGameType(player) || players.can(PlayerAction::ClearInventory, player) ||
           players.can(PlayerAction::Ban, player);
}

void PlayersPage::update() {
    shown = players.getPlayers();
    shownBans = players.getBans();
    // The one who manages the others stands above them
    if (world.canEdit())
        std::stable_partition(shown.begin(), shown.end(), [](const auto& player) { return player.isSelf; });
    build();
}

void PlayersPage::build() {
    rows.clearAll();
    cards.clear();
    bans = nullptr;
    bannedName = nullptr;

    bool isAfterValue = false;
    for (const WorldPlayer& player : shown) {
        const bool isManaged = manages(players, player);
        if (isManaged && (isAfterValue || &player == &shown.front())) addSpace(isAfterValue ? 3 : 1);
        isAfterValue = !isManaged;
        addPlayer(player);
    }
    if (players.canBan()) {
        if (isAfterValue) addSpace(3);
        addBans();
    }

    const std::string count = WorldText::countPlayers(players);
    isReadOnly = !world.canEdit();
    note = isReadOnly ? I18n::get("gui.readOnly") : isPlayed ? count : I18n::format("players.total", {count});
}

void PlayersPage::addPlayer(const WorldPlayer& player) {
    const std::string name = WorldText::getName(player), value = WorldText::describe(player);
    if (!manages(players, player)) {
        ValueRow& row = rows.addChild(new ValueRow(name, value, true));
        row.leftInset = FaceInset;
        row.rightInset = PageLayout::OptionInset;
        return;
    }
    FoldingGroup& group = rows.addGroup(new FoldingGroup(name, value, true));
    PlayerCard& card = group.add(new PlayerCard(font, players, player, isPlayed && world.canEditEntry()));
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
    if (action == PlayerAction::ForgetPassword) {
        askQuestion(
            screen, I18n::format("players.forgetQuestion", {player.name}), I18n::get("players.forgetWarning"),
            I18n::get("options.reset"), ButtonColor::Red, finish
        );
        return;
    }
    finish();
}

void PlayersPage::addBans() {
    const std::string unban = I18n::get("players.unban"), ban = I18n::get("players.action.ban");
    const int buttonWidth = (std::max)(font.width(unban), font.width(ban)) + 14;
    constexpr int Above = 8;

    bans = &rows.addGroup(new FoldingGroup(I18n::get("players.banned"), std::to_string(shownBans.size())));
    int above = Above;
    for (const BannedPlayer& banned : shownBans) {
        std::string date;
        if (banned.date.ok()) {
            const auto day = std::chrono::sys_days(banned.date).time_since_epoch();
            date = PlayListText::lastPlayed(getEpochTimeS(), std::chrono::seconds(day).count());
        }
        auto* row = new ValueRow(banned.name, date, true);
        row->isBright = false;
        row->isValueSpare = true;
        auto* button = new TextButton(unban);
        button->onClick = [this, name = banned.name] { players.unban(name); };
        bans->add(new RowWithButton(row, button, buttonWidth, {above, 4, PageLayout::OptionInset, 8}));
        above = 0;
    }

    bannedName = new TextField();
    bannedName->name = bannedName->hint = I18n::get("players.name");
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
    bans->add(new RowWithButton(bannedName, button, buttonWidth, {above, 8, PageLayout::OptionInset, 4}));
}

void PlayersPage::tick() {
    if (scrollsToOpened) {
        for (const Card& card : cards)
            if (card.group->isOpen()) rows.scrollTo(*card.group);
        scrollsToOpened = false;
    }
    // The box that is typed into stays
    if (bannedName && bannedName->focused) return;

    std::vector<WorldPlayer> now = players.getPlayers();
    if (world.canEdit())
        std::stable_partition(now.begin(), now.end(), [](const auto& player) { return player.isSelf; });
    if (!isStale && now == shown && players.getBans() == shownBans && isReadOnly == !world.canEdit()) return;

    isStale = false;
    opened.reset();
    for (const Card& card : cards)
        if (card.group->isOpen()) opened = card.id;
    const bool hasOpenBans = bans && bans->isOpen();
    const std::string typed = bannedName ? bannedName->text : "";
    update();
    if (bans) bans->setOpen(hasOpenBans);
    if (bannedName) bannedName->text = typed;
    screen.pageChanged();
}
