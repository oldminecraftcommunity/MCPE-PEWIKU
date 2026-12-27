#include "PasswordPrompt.h"

#include <optional>
#include <utility>
#include <vector>

#include "../../util/StringUtils.h"

PasswordPrompt::PasswordPrompt(std::string path, Send send) : file(std::move(path)), send(std::move(send)) {}

void PasswordPrompt::loadKeys() {
    const std::optional<std::vector<std::string>> lines = file.readChanged();
    if (!lines) return;
    keys.clear();
    for (const std::string& line : *lines) {
        const std::string::size_type space = line.find(' ');
        PasswordMark::Salt salt = {};
        PasswordMark::Key key = {};
        if (space != std::string::npos && Util::fromHex(line.substr(0, space), salt) &&
            Util::fromHex(line.substr(space + 1), key))
            keys[salt] = key;
    }
}

void PasswordPrompt::saveKeys() {
    std::vector<std::string> lines;
    for (const auto& [salt, key] : keys)
        lines.push_back(Util::toHex(salt) + ' ' + Util::toHex(key));
    file.write(lines);
}

void PasswordPrompt::ask(const PasswordQuestion& newQuestion) {
    question = newQuestion;
    if (!question.isRepeated) typed.clear();
    loadKeys();
    // The kept key was wrong too
    if (question.isRepeated && keys.erase(question.salt) != 0) saveKeys();

    const auto kept = keys.find(question.salt);
    isShown = question.isNew || kept == keys.end();
    if (!isShown) send(PasswordAnswer::make(question, kept->second));
}

void PasswordPrompt::enter(const std::string& password) {
    if (!isShown || password.empty()) return;
    isShown = false;
    typed = password;

    const PasswordMark::Key key = PasswordMark::makeKey(password, question.salt, question.iterations);
    loadKeys();
    keys[question.salt] = key;
    saveKeys();
    send(PasswordAnswer::make(question, key));
}

void PasswordPrompt::cancel() {
    isShown = false;
    typed.clear();
}
