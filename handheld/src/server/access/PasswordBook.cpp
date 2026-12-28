#include "PasswordBook.h"

#include <algorithm>
#include <sstream>
#include <utility>

#include "../../util/StringUtils.h"

namespace {

constexpr const char* HostWords[] = {"server", "operator"};
constexpr const char* NickWord = "player";

std::string format(const std::optional<PasswordMark>& mark) {
    if (!mark) return "0 - -";
    return std::to_string(mark->iterations) + ' ' + Util::toHex(mark->salt) + ' ' + Util::toHex(mark->mark);
}

std::optional<PasswordMark> readMark(std::istringstream& text) {
    PasswordMark mark;
    std::string salt, key;
    text >> mark.iterations >> salt >> key;
    const bool isWhole = mark.iterations > 0 && mark.iterations <= PasswordMark::MaxIterations &&
                         Util::fromHex(salt, mark.salt) && Util::fromHex(key, mark.mark);
    return isWhole ? std::optional(mark) : std::nullopt;
}

} // namespace

PasswordBook::PasswordBook(const std::string& folder, int iterations)
    : file(folder.empty() ? "" : folder + "/passwords.txt"), iterations(iterations) {
    reload();
}

PasswordBook::~PasswordBook() {
    if (file.isKept()) finish();
}

bool PasswordBook::reload() {
    const std::optional<std::vector<std::string>> lines = file.readChanged();
    if (!lines) return false;
    hostMarks = {};
    nicks.clear();
    for (const std::string& line : *lines)
        parse(line);
    return true;
}

void PasswordBook::parse(const std::string& line) {
    std::istringstream text(line);
    std::string word;
    text >> word;
    for (std::size_t i = 0; i < hostMarks.size(); ++i)
        if (word == HostWords[i]) hostMarks[i] = readMark(text);
    if (word != NickWord) return;

    Nick nick;
    text >> nick.characterId;
    nick.mark = readMark(text);
    std::getline(text, nick.name);
    nick.name = Util::stringTrim(nick.name);
    if (!nick.name.empty()) nicks.push_back(std::move(nick));
}

void PasswordBook::save() {
    std::vector<std::string> lines;
    for (std::size_t i = 0; i < hostMarks.size(); ++i)
        if (hostMarks[i]) lines.push_back(std::string(HostWords[i]) + ' ' + format(hostMarks[i]));
    for (const Nick& nick : nicks)
        lines.push_back(
            std::string(NickWord) + ' ' + std::to_string(nick.characterId) + ' ' + format(nick.mark) + ' ' + nick.name
        );
    file.write(lines);
}

const PasswordMark* PasswordBook::get(HostPassword password) const {
    const std::optional<PasswordMark>& mark = hostMarks[static_cast<std::size_t>(password)];
    return mark ? &*mark : nullptr;
}

bool PasswordBook::has(HostPassword password) const {
    return get(password) || newMarks[static_cast<std::size_t>(password)].isRunning();
}

void PasswordBook::set(HostPassword password, const std::string& text) {
    reload();
    std::optional<PasswordMark>& mark = hostMarks[static_cast<std::size_t>(password)];
    BackgroundTask<PasswordMark>& newMark = newMarks[static_cast<std::size_t>(password)];
    if (!text.empty()) {
        newMark = BackgroundTask<PasswordMark>([text, mark, iterations = iterations] {
            return mark && mark->isOf(text) ? *mark : PasswordMark::make(text, iterations);
        });
        return;
    }
    newMark = {};
    if (!mark) return;
    mark.reset();
    isChanged = true;
    save();
}

bool PasswordBook::update() {
    for (std::size_t i = 0; i < newMarks.size(); ++i) {
        if (!newMarks[i].isReady()) continue;
        const PasswordMark made = newMarks[i].take();
        if (hostMarks[i] && hostMarks[i]->salt == made.salt) continue;
        reload();
        hostMarks[i] = made;
        isChanged = true;
        save();
    }
    return std::exchange(isChanged, false);
}

void PasswordBook::finish() {
    for (std::size_t i = 0; i < newMarks.size(); ++i)
        newMarks[i].wait();
    isChanged = update();
}

void PasswordBook::takeFrom(PasswordBook& other) {
    other.finish();
    reload();
    for (std::size_t i = 0; i < hostMarks.size(); ++i) {
        if (!other.hostMarks[i]) continue;
        hostMarks[i] = other.hostMarks[i];
        isChanged = true;
    }
    if (isChanged) save();
}

const PasswordBook::Nick* PasswordBook::find(const std::string& name) const {
    const std::string folded = Util::foldCase(name);
    const auto it =
        std::find_if(nicks.begin(), nicks.end(), [&](const Nick& nick) { return Util::foldCase(nick.name) == folded; });
    return it == nicks.end() ? nullptr : &*it;
}

PasswordBook::Nick* PasswordBook::find(const std::string& name) {
    return const_cast<Nick*>(std::as_const(*this).find(name));
}

const PasswordMark* PasswordBook::getNickMark(const std::string& name) const {
    const Nick* nick = find(name);
    return nick && nick->mark ? &*nick->mark : nullptr;
}

void PasswordBook::setNick(const std::string& name, const PasswordMark& mark, int characterId) {
    reload();
    Nick* nick = find(name);
    if (!nick) nick = &nicks.emplace_back();
    *nick = {name, characterId, mark};
    save();
}

void PasswordBook::forget(const std::string& name) {
    reload();
    Nick* nick = find(name);
    if (!nick) return;
    nick->mark.reset();
    save();
}

void PasswordBook::removeCharacter(int characterId) {
    reload();
    if (std::erase_if(nicks, [&](const Nick& nick) { return nick.characterId == characterId; }) > 0) save();
}

int PasswordBook::getCharacterId(const std::string& name) const {
    const Nick* nick = find(name);
    return nick ? nick->characterId : 0;
}

std::string PasswordBook::getNick(int characterId) const {
    const auto it =
        std::find_if(nicks.begin(), nicks.end(), [&](const Nick& nick) { return nick.characterId == characterId; });
    return it == nicks.end() ? "" : it->name;
}
