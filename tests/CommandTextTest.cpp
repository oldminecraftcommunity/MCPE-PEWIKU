#include <doctest/doctest.h>

#include "network/command/CommandText.h"

TEST_CASE("A command has a name and arguments in brackets") {
    const std::optional<Command> command = Command::parse("world.setBlock(1,-2,3,4)");
    REQUIRE(command);
    CHECK(command->name == "world.setBlock");
    CHECK(command->arguments == "1,-2,3,4");

    const std::optional<Command> chat = Command::parse("chat.post(hello (world))");
    REQUIRE(chat);
    CHECK(chat->arguments == "hello (world)");

    const std::optional<Command> empty = Command::parse("player.getPos()");
    REQUIRE(empty);
    CHECK(empty->arguments.empty());
}

TEST_CASE("A command without a bracket is an error") {
    CHECK_FALSE(Command::parse(""));
    CHECK_FALSE(Command::parse("player.getPos"));
    CHECK_FALSE(Command::parse("chat.post(hello"));
    CHECK_FALSE(Command::parse(")chat.post("));
}
