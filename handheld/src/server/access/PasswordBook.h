#pragma once

#include <array>
#include <optional>
#include <string>
#include <vector>

#include "../../network/password/PasswordMark.h"
#include "../../util/BackgroundTask.h"
#include "../../util/ListFile.h"
#include "../../world/settings/WorldSettings.h"

// passwords.txt: the marks of the passwords, not the passwords, and the characters that the nicks own.
// Without its line a nick is free again
class PasswordBook
{
public:
    /// @param iterations For the new passwords
    explicit PasswordBook(const std::string& folder, int iterations = PasswordMark::UsualIterations);
    /// Keeps the passwords that were set just before
    ~PasswordBook();

    /// False when the file is the same as it was
    bool reload();

    int getIterations() const { return iterations; }

    /// Also while its mark is being made
    bool has(HostPassword password) const;
    /// Null when there is no password or its first mark is not ready
    const PasswordMark* get(HostPassword password) const;
    /// An empty text removes the password. The same one keeps the mark, so no device has to ask again. The mark of
    /// a new one takes a while and is made in the background, the old one is good until then
    void set(HostPassword password, const std::string& text);
    /// Takes the marks that are ready
    /// @return True when the passwords are not the same as at the last call
    bool update();
    /// Waits for the marks that are being made, and takes them
    void finish();
    /// Those of a host, from a book without a file
    void takeFrom(PasswordBook& other);

    bool hasNick(const std::string& name) const { return getNickMark(name) != nullptr; }
    const PasswordMark* getNickMark(const std::string& name) const;
    void setNick(const std::string& name, const PasswordMark& mark, int characterId);
    /// Only the password: the nick keeps its character
    void forget(const std::string& name);
    /// The nick and its password: the character is gone
    void removeCharacter(int characterId);
    /// 0 when the nick owns none
    int getCharacterId(const std::string& name) const;
    /// The nick that owns the character, empty when it is free
    std::string getNick(int characterId) const;

private:
    struct Nick {
        std::string name;
        int characterId = 0;
        std::optional<PasswordMark> mark;
    };

    void parse(const std::string& line);
    void save();
    const Nick* find(const std::string& name) const;
    Nick* find(const std::string& name);

    ListFile file;
    const int iterations;
    // By HostPassword
    std::array<std::optional<PasswordMark>, 2> hostMarks;
    std::array<BackgroundTask<PasswordMark>, 2> newMarks;
    bool isChanged = false;
    std::vector<Nick> nicks;
};
