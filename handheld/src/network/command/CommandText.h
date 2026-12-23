#pragma once

#include <cstddef>
#include <optional>
#include <string>

/// A command of the command server: name(arguments)
struct Command {
    std::string name;
    std::string arguments;

    static std::optional<Command> parse(const std::string& line);
};

/// Collects a line that comes from the socket in parts
class LineBuffer
{
public:
    static constexpr std::size_t MaxLength = 1024;

    /// @return The line without its end when c ends it
    std::optional<std::string> add(char c);

private:
    std::string text;
};
