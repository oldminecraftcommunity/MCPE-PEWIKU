#pragma once

#include <array>
#include <optional>
#include <string>
#include <vector>

#include "../../network/password/PasswordMark.h"
#include "../../world/settings/WorldSettings.h"
#include "../../util/ListFile.h"

// passwords.txt: the marks of the passwords, not the passwords, and the characters that the nicks own.
// Without its line a nick is free again
class PasswordBook
{
public:
    /// @param iterations For the new passwords
    explicit PasswordBook(const std::string& folder, int iterations = PasswordMark::UsualIterations);

    /// False when the file is the same as it was
    bool reload();

    int getIterations() const { return iterations; }

    bool has(HostPassword password) const { return get(password) != nullptr; }
    /// Null when there is no password
    const PasswordMark* get(HostPassword password) const;
    /// The same text keeps the mark, so no device has to ask again. An empty one removes the password
    void set(HostPassword password, const std::string& text);

    bool hasNick(const std::string& name) const { return getNickMark(name) != nullptr; }
    const PasswordMark* getNickMark(const std::string& name) const;
    void setNick(const std::string& name, const PasswordMark& mark, int characterId);
    /// Only the password: the nick keeps its character
    void forget(const std::string& name);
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
    std::vector<Nick> nicks;
};
