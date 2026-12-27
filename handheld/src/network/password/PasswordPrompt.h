#pragma once

#include <functional>
#include <map>
#include <string>

#include "../../util/ListFile.h"
#include "PasswordQuestion.h"

// The question of a host for a password. The player types each password once on a device: next time the kept key
// answers. A window shows the question while it is open
class PasswordPrompt
{
public:
    // Without a window the hosts must not ask, see GuestFeatures. The new interface brings one
    static constexpr bool HasWindow = false;

    using Send = std::function<void(const PasswordAnswer&)>;

    /// @param path The file of the kept keys: a line is the salt and the key
    PasswordPrompt(std::string path, Send send);

    void ask(const PasswordQuestion& newQuestion);

    bool isOpen() const { return isShown; }
    const PasswordQuestion& getQuestion() const { return question; }
    /// Takes a moment: the key is slow to make on purpose
    void enter(const std::string& password);
    /// The host gets no answer: the player leaves the server, or plays on without the rights of an operator
    void cancel() { isShown = false; }

private:
    void loadKeys();
    void saveKeys();

    ListFile file;
    const Send send;
    std::map<PasswordMark::Salt, PasswordMark::Key> keys;
    PasswordQuestion question;
    bool isShown = false;
};
