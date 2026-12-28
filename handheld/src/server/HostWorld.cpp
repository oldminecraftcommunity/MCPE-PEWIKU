#include "HostWorld.h"

#include <algorithm>

#include "../locale/I18n.h"
#include "../network/ChatText.h"
#include "../util/StringUtils.h"
#include "../world/entity/DamageSource.h"
#include "../world/entity/player/Player.h"
#include "../world/level/Level.h"
#include "DeathMessage.h"
#include "NoticeAudience.h"
#include "WorldHost.h"
#include "access/WorldAccess.h"

using Kind = WorldNotice::Kind;

namespace {

// Nothing when nobody is told about the action
std::optional<Kind> getNoticeKind(PlayerAction action) {
    switch (action) {
    case PlayerAction::ClearInventory: return Kind::ItemsCleared;
    case PlayerAction::Kill: return Kind::Killed;
    case PlayerAction::Kick: return Kind::Kicked;
    case PlayerAction::Ban: return Kind::Banned;
    case PlayerAction::Unban: return Kind::Unbanned;
    case PlayerAction::MakeOperator: return Kind::OperatorMade;
    case PlayerAction::TakeOperator: return Kind::OperatorTaken;
    // Until the new password is there, anyone can take the nick
    case PlayerAction::ForgetPassword:
    case PlayerAction::Delete: break;
    }
    return std::nullopt;
}

std::string describeLeaving(const Player& player) {
    return I18n::format("multiplayer.player.left", {player.name});
}

std::vector<std::string> getNames(const std::vector<BannedPlayer>& bans) {
    std::vector<std::string> names;
    for (const BannedPlayer& ban : bans)
        names.push_back(ban.name);
    return names;
}

// The names of one list that the other one lacks
std::vector<std::string> subtract(std::vector<std::string> names, const std::vector<std::string>& others) {
    std::erase_if(names, [&](const std::string& name) {
        return std::ranges::find(others, Util::foldCase(name), Util::foldCase) != others.end();
    });
    return names;
}

} // namespace

HostWorld::HostWorld(Level& level, const std::string& folder, WorldAccess& access, WorldHost& host)
    : level(level), access(access), host(host), guests(folder, access, &level.players) {}

LevelData& HostWorld::getData() {
    return *level.getLevelData();
}

void HostWorld::setGameType(int gameType) {
    gameType = LevelSettings::validateGameType(gameType);
    const bool isNew = gameType != getGameType();
    getData().setGameType(gameType);
    for (Player* player : level.players)
        host.updateGameType(*player);
    changed();
    if (isNew) tell({Kind::GameType, "", 0, gameType});
}

void HostWorld::setDifficulty(int difficulty) {
    const std::optional<int> old = getDifficulty();
    level.setDifficulty(difficulty);
    changed();
    if (getDifficulty() != old) tell({Kind::Difficulty, "", 0, *getDifficulty()});
}

void HostWorld::setRule(WorldRule rule, bool isOn) {
    const bool isNew = isOn != getRule(rule);
    LevelDataSettings::setRule(rule, isOn);
    if (isNew && WorldRules::getInfo(rule).group != WorldRuleGroup::Entry)
        tell({Kind::Rule, "", static_cast<int>(rule), isOn});
}

void HostWorld::resetRules() {
    const bool isNew = countChangedRules() > 0;
    LevelDataSettings::resetRules();
    if (isNew) tell({Kind::RulesReset});
}

void HostWorld::applyRule(WorldRule rule, bool isOn) {
    if (rule == WorldRule::DayCycle)
        level.setDayCycle(isOn);
    else
        LevelDataSettings::applyRule(rule, isOn);
    level.updateAdventureSettings();
}

void HostWorld::changed() {
    level.saveLevelData();
    host.tellGuests();
}

void HostWorld::say(const std::string& text) {
    const std::string line = ChatText::clean(text);
    if (!line.empty()) tell({Kind::Said, "", 0, 0, line});
}

bool HostWorld::hasPassword(HostPassword password) const {
    return access.passwords.has(password);
}

void HostWorld::setPassword(HostPassword password, const std::string& text) {
    access.passwords.set(password, text);
}

void HostWorld::tick() {
    if (access.passwords.update()) accessChanged();
}

bool HostWorld::isActor(const Player& player) const {
    if (actor.role != PlayerRole::Host) return player.entityId == actor.id;
    return host.describe(player).role == PlayerRole::Host;
}

std::string HostWorld::getActorName() const {
    if (actor.role != PlayerRole::Host) return actor.name;
    const auto self = std::ranges::find_if(level.players, [this](const Player* player) { return isActor(*player); });
    // The owner of a dedicated server is not in the game
    return self == level.players.end() ? ChatText::ServerName : (*self)->name;
}

void HostWorld::tell(WorldNotice notice, const Player* about, const std::string& otherwise) {
    const bool isToSelf = about && isActor(*about);
    if (isToSelf && notice.kind != Kind::PlayerGameType) return tellEveryone(otherwise);

    // This one sees it without a line, or has got another one from the game
    const bool isSeen = isToSelf || notice.kind == Kind::Kicked || notice.kind == Kind::Banned ||
                        (about && notice.kind == Kind::PlayerGameType && host.describe(*about).isOldClient);
    const std::string author = getActorName();
    const ChatNotices notices = getRules().getNotices();
    const std::vector<const Player*> readers = host.getReaders();
    const bool isActorAlone = std::ranges::count_if(readers, [](const Player* reader) { return reader; }) == 1;
    for (const Player* reader : readers) {
        notice.isAboutReader = reader && reader == about;
        notice.isOwn = reader && isActor(*reader);
        if (notice.isAboutReader && isSeen) continue;

        // The window of a server keeps everything
        NoticeView view = NoticeView::WithAuthor;
        if (notice.isOwn && isActorAlone && notice.kind != Kind::Said)
            view = NoticeView::Hidden;
        else if (reader)
            view = NoticeAudience::getView(notice.kind, notices, host.describe(*reader).role, notice.isAboutReader);

        if (view != NoticeView::Hidden) {
            notice.author = view == NoticeView::WithAuthor ? author : "";
            host.tell(reader, notice);
        } else if (!otherwise.empty()) {
            host.tell(reader, ChatLine{ChatSpeaker::Game, "", otherwise});
        }
    }
}

void HostWorld::tellEveryone(const std::string& text, const Player* except) {
    if (text.empty()) return;
    for (const Player* reader : host.getReaders())
        if (!except || reader != except) host.tell(reader, ChatLine{ChatSpeaker::Game, "", text});
}

Player* HostWorld::find(int id) const {
    for (Player* player : level.players)
        if (player->entityId == id) return player;
    return nullptr;
}

Player* HostWorld::find(const std::string& nick) const {
    const std::string folded = Util::foldCase(nick);
    for (Player* player : level.players)
        if (Util::foldCase(player->name) == folded) return player;
    return nullptr;
}

std::optional<WorldPlayer> HostWorld::findAway(int id) const {
    for (const WorldPlayer& player : getAwayPlayers())
        if (player.id == id) return player;
    return std::nullopt;
}

WorldPlayer HostWorld::describe(const Player& player) const {
    WorldPlayer result = host.describe(player);
    if (actor.role != PlayerRole::Host) result.isSelf = result.id == actor.id;
    return result;
}

std::vector<WorldPlayer> HostWorld::getPlayers() const {
    std::vector<WorldPlayer> players;
    for (const Player* player : level.players)
        players.push_back(host.describe(*player));
    return players;
}

std::vector<WorldPlayer> HostWorld::getAwayPlayers() const {
    return guests.getPlayers();
}

int HostWorld::getMaxPlayers() const {
    return host.getMaxPlayers();
}

std::vector<BannedPlayer> HostWorld::getBans() const {
    return access.bans.getPlayers();
}

bool HostWorld::can(PlayerAction action, const WorldPlayer& player) const {
    return isAllowed(action, actor.role, player) && access.isPossible(action, player.name);
}

void HostWorld::act(PlayerAction action, int id) {
    if (Player* player = find(id)) {
        if (can(action, describe(*player))) act(action, *player);
        return;
    }
    const std::optional<WorldPlayer> away = findAway(id);
    if (!away || !can(action, *away)) return;
    guests.act(action, id);
    if (const std::optional<Kind> kind = getNoticeKind(action)) {
        // The rights go with the nick, and another guest can play under it
        const bool isAboutNick = kind == Kind::OperatorMade || kind == Kind::OperatorTaken;
        tell({*kind, away->name}, isAboutNick ? find(away->name) : nullptr);
    }
    // Another guest with the same name or from the same device can be in the game
    accessChanged();
}

void HostWorld::act(PlayerAction action, Player& player) {
    switch (action) {
    case PlayerAction::ClearInventory:
        player.clearItems();
        host.sendInventory(player);
        tell({Kind::ItemsCleared, player.name}, &player);
        break;
    case PlayerAction::Kill: kill(player); break;
    case PlayerAction::Kick: expel(player, DisconnectReason::Kicked); break;
    case PlayerAction::Ban:
        access.bans.add(player.name, player.clientId);
        expel(player, DisconnectReason::Banned);
        break;
    case PlayerAction::MakeOperator:
        access.operators.add(player.name);
        tell({Kind::OperatorMade, player.name}, &player);
        host.updateOperatorQuestion(player);
        break;
    case PlayerAction::TakeOperator:
        access.operators.remove(player.name);
        tell({Kind::OperatorTaken, player.name}, &player);
        host.updateOperatorQuestion(player);
        break;
    case PlayerAction::ForgetPassword: access.passwords.forget(player.name); break;
    // Only for those who are away
    case PlayerAction::Unban:
    case PlayerAction::Delete: break;
    }
    host.tellGuests();
}

void HostWorld::kill(Player& player) {
    if (player.health <= 0) return;
    player.kill();
    const bool isDeathShown = getRule(WorldRule::DeathMessages);
    const std::string death = isDeathShown ? describeDeath(player, DamageSource(DamageCause::Override)) : "";
    tell({Kind::Killed, player.name}, &player, death);
}

void HostWorld::expel(Player& player, DisconnectReason reason) {
    const Kind kind = reason == DisconnectReason::Banned ? Kind::Banned : Kind::Kicked;
    tell({kind, player.name}, &player, describeLeaving(player));
    host.disconnect(player, reason);
}

bool HostWorld::canSetGameType(const WorldPlayer& player) const {
    return manages(actor.role, player);
}

void HostWorld::setPlayerGameType(int id, int gameType) {
    if (gameType != GameType::Undefined) gameType = LevelSettings::validateGameType(gameType);
    Player* player = find(id);
    const std::optional<WorldPlayer> target = player ? describe(*player) : findAway(id);
    if (!target || !canSetGameType(*target)) return;
    if (player) {
        player->ownGameType = gameType;
        host.updateGameType(*player);
    } else {
        guests.setGameType(id, gameType);
    }
    host.tellGuests();

    // "As in the world" may be the mode that the player had
    const auto getMode = [this](int own) { return own == GameType::Undefined ? getGameType() : own; };
    const int mode = getMode(gameType);
    if (mode != getMode(target->ownGameType)) tell({Kind::PlayerGameType, target->name, 0, mode}, player);
}

void HostWorld::ban(const std::string& name) {
    const std::string nick = ChatText::cleanName(name);
    if (nick.empty()) return;
    if (const Player* player = find(nick)) return act(PlayerAction::Ban, player->entityId);
    // An operator cannot reach the others while they are away either
    if (actor.role != PlayerRole::Host && access.operators.has(nick)) return;
    const bool isNew = !access.bans.has(nick, 0);
    access.bans.add(nick);
    host.tellGuests();
    if (isNew) tell({Kind::Banned, nick});
}

void HostWorld::unban(const std::string& name) {
    const bool wasBanned = access.bans.has(name, 0);
    access.bans.remove(name);
    host.tellGuests();
    if (wasBanned) tell({Kind::Unbanned, name});
}

WorldInfo HostWorld::getInfoFor(const Player& guest) const {
    WorldInfo info;
    info.name = host.getServerName();
    info.gameType = getGameType();
    info.rules = getRules().getBits(info.gameType);
    info.notices = getRules().getNotices();
    info.maxPlayers = getMaxPlayers();
    info.players = getPlayers();
    for (WorldPlayer& player : info.players)
        if (player.id != guest.entityId) player.needsPassword = false;
    if (host.describe(guest).role == PlayerRole::Operator) {
        info.awayPlayers = getAwayPlayers();
        info.bans = getBans();
    }
    return info;
}

void HostWorld::carryOut(const WorldRequest& request, const Player& from) {
    const PlayerRole role = host.describe(from).role;
    if (role != PlayerRole::Operator) return;
    actor = {role, from.entityId, from.name};
    execute(request);
    actor = Actor();
}

void HostWorld::execute(const WorldRequest& request) {
    switch (request.kind) {
    case WorldRequest::Kind::SetGameType: return setGameType(request.value);
    case WorldRequest::Kind::SetDifficulty: return setDifficulty(request.value);
    case WorldRequest::Kind::SetRule: {
        if (request.id < 0 || request.id >= WorldRules::Count) return;
        const auto rule = static_cast<WorldRule>(request.id);
        // Who may enter is up to the host alone
        if (WorldRules::getInfo(rule).group != WorldRuleGroup::Entry) setRule(rule, request.value != 0);
        return;
    }
    case WorldRequest::Kind::ResetRules: return resetRules();
    case WorldRequest::Kind::SetPlayerGameType: return setPlayerGameType(request.id, request.value);
    case WorldRequest::Kind::Act: return act(static_cast<PlayerAction>(request.value), request.id);
    case WorldRequest::Kind::Ban: return ban(request.text);
    case WorldRequest::Kind::Unban: return unban(request.text);
    case WorldRequest::Kind::Say: return say(request.text);
    }
}

void HostWorld::guestLeaves(const Player& player) {
    guests.refresh(player.characterId);
}

void HostWorld::reload() {
    const bool areGuestsNew = guests.reload();
    const std::vector<std::string> oldBans = getNames(getBans()), oldOperators = access.operators.getNames();
    if (!access.reload()) {
        if (areGuestsNew) host.tellGuests();
        return;
    }

    const std::vector<std::string> bans = getNames(getBans()), operators = access.operators.getNames();
    for (const std::string& name : subtract(bans, oldBans)) {
        if (Player* player = find(name))
            expel(*player, DisconnectReason::Banned);
        else
            tell({Kind::Banned, name});
    }
    for (const std::string& name : subtract(oldBans, bans))
        tell({Kind::Unbanned, name});
    // Without the password they have no rights
    if (hasPassword(HostPassword::Operator)) {
        for (const std::string& name : subtract(operators, oldOperators))
            tell({Kind::OperatorMade, name}, find(name));
        for (const std::string& name : subtract(oldOperators, operators))
            tell({Kind::OperatorTaken, name}, find(name));
    }
    accessChanged();
}

void HostWorld::accessChanged() {
    const PlayerList players = level.players;
    for (Player* player : players)
        checkAccess(*player);
    host.tellGuests();
}

void HostWorld::checkAccess(Player& player) {
    if (host.describe(player).role == PlayerRole::Host) return;
    if (!access.bans.has(player.name, player.clientId)) return host.updateOperatorQuestion(player);
    // The ban can be of another nick from this device
    tellEveryone(describeLeaving(player), &player);
    host.disconnect(player, DisconnectReason::Banned);
}
