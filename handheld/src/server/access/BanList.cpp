#include "BanList.h"

#include <algorithm>
#include <chrono>
#include <ctime>
#include <format>
#include <optional>
#include <sstream>

#include "../../util/StringUtils.h"

namespace {

std::chrono::year_month_day getToday() {
    const std::time_t now = std::time(nullptr);
    const std::tm today = *std::localtime(&now);
    return std::chrono::year(today.tm_year + 1900) / (today.tm_mon + 1) / today.tm_mday;
}

} // namespace

BanList::BanList(const std::string& folder) : file(folder.empty() ? "" : folder + "/bans.txt") {
    reload();
}

bool BanList::reload() {
    const std::optional<std::vector<std::string>> lines = file.readChanged();
    if (!lines) return false;
    bans.clear();
    for (const std::string& line : *lines)
        bans.push_back(parse(line));
    return true;
}

BanList::Ban BanList::parse(const std::string& line) {
    std::istringstream text(line);
    int year = 0, month = 0, day = 0, clientId = 0;
    char dash1 = 0, dash2 = 0;
    std::string name;
    text >> year >> dash1 >> month >> dash2 >> day >> clientId;
    const std::chrono::year_month_day date = std::chrono::year(year) / month / day;
    if (!text || dash1 != '-' || dash2 != '-' || !date.ok()) return {{line, {}}, 0};
    std::getline(text, name);
    return {{Util::stringTrim(name), date}, clientId};
}

std::string BanList::format(const Ban& ban) {
    const std::chrono::year_month_day date = ban.player.date;
    if (!date.ok()) return ban.player.name;
    return std::format(
        "{:04}-{:02}-{:02} {} {}", static_cast<int>(date.year()), static_cast<unsigned>(date.month()),
        static_cast<unsigned>(date.day()), ban.clientId, ban.player.name
    );
}

void BanList::save() {
    std::vector<std::string> lines;
    for (const Ban& ban : bans)
        lines.push_back(format(ban));
    file.write(lines);
}

void BanList::add(const std::string& name, int clientId) {
    reload();
    const std::string folded = Util::foldCase(name);
    const auto it = std::find_if(bans.begin(), bans.end(), [&](const Ban& ban) {
        return Util::foldCase(ban.player.name) == folded;
    });
    if (it == bans.end())
        bans.push_back({{name, getToday()}, clientId});
    else if (clientId != 0)
        *it = {{name, getToday()}, clientId};
    save();
}

bool BanList::isOf(const Ban& ban, const std::string& foldedName, int clientId) {
    return Util::foldCase(ban.player.name) == foldedName || (clientId != 0 && ban.clientId == clientId);
}

void BanList::remove(const std::string& name, int clientId) {
    reload();
    std::erase_if(bans, [&, folded = Util::foldCase(name)](const Ban& ban) { return isOf(ban, folded, clientId); });
    save();
}

bool BanList::has(const std::string& name, int clientId) const {
    return std::any_of(bans.begin(), bans.end(), [&, folded = Util::foldCase(name)](const Ban& ban) {
        return isOf(ban, folded, clientId);
    });
}

std::vector<BannedPlayer> BanList::getPlayers() const {
    std::vector<BannedPlayer> players;
    for (const Ban& ban : bans)
        players.push_back(ban.player);
    return players;
}
