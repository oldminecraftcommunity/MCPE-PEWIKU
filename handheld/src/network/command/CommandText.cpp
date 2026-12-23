#include "CommandText.h"

#include <utility>

std::optional<Command> Command::parse(const std::string& line) {
    const std::size_t open = line.find('(');
    if (open == std::string::npos) return std::nullopt;

    const std::size_t close = line.rfind(')');
    if (close == std::string::npos || close < open) return std::nullopt;

    return Command{line.substr(0, open), line.substr(open + 1, close - open - 1)};
}

std::optional<std::string> LineBuffer::add(char c) {
    if (c == '\n') return std::exchange(text, {});

    text += c;
    if (text.size() >= MaxLength) text.clear();
    return std::nullopt;
}
