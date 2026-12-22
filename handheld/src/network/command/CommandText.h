#pragma once

#include <optional>
#include <string>

/// A command of the command server: name(arguments)
struct Command {
	std::string name;
	std::string arguments;

	static std::optional<Command> parse(const std::string& line);
};
