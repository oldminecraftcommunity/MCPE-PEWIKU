#include "CommandText.h"

std::optional<Command> Command::parse(const std::string& line) {
	const std::size_t open = line.find('(');
	if (open == std::string::npos) return std::nullopt;

	const std::size_t close = line.rfind(')');
	if (close == std::string::npos || close < open) return std::nullopt;

	return Command{line.substr(0, open), line.substr(open + 1, close - open - 1)};
}
