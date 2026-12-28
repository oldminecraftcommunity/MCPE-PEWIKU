#pragma once

#include <functional>
#include <map>
#include <string>

#include "../../util/BackgroundTask.h"
#include "../../util/ListFile.h"
#include "PasswordQuestion.h"

// The question of a host for a password. The player types each password once on a device: next time the kept key
// answers. A window shows the question while it is open
class PasswordPrompt
{
public:
    // Without a window the hosts must not ask, see GuestFeatures
    static constexpr bool HasWindow = true;

    using Send = std::function<void(const PasswordAnswer&)>;

    /// @param path The file of the kept keys: a line is the salt and the key
    PasswordPrompt(std::string path, Send send);

    void ask(const PasswordQuestion& newQuestion);

    /// The window has to be on the screen
    bool isOpen() const { return isShown; }
    /// The player has not answered yet, also when the window is closed
    bool isWaiting() const { return isUnanswered; }
    void reopen() { isShown = isUnanswered; }
    const PasswordQuestion& getQuestion() const { return question; }
    /// What the player has typed and the host has not taken, to be corrected
    const std::string& getWrongPassword() const { return typed; }
    /// The answer goes to the host in one of the next ticks: its key is slow to make on purpose
    void enter(const std::string& password);
    bool isCounting() const { return newKey.isRunning(); }
    void tick();
    /// The host gets no answer: the player leaves the server, or plays on without the rights of an operator
    void cancel();
    /// The host needs no answer any more
    void withdraw();

private:
    void loadKeys();
    void saveKeys();

    ListFile file;
    const Send send;
    std::map<PasswordMark::Salt, PasswordMark::Key> keys;
    PasswordQuestion question;
    std::string typed;
    BackgroundTask<PasswordMark::Key> newKey;
    bool isShown = false, isUnanswered = false;
};
