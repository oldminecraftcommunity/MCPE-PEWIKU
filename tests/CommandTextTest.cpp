#include <doctest/doctest.h>

#include "network/command/CommandText.h"

namespace {

std::optional<std::string> add(LineBuffer& buffer, const std::string& text) {
    std::optional<std::string> line;
    for (char c : text) {
        line = buffer.add(c);
    }
    return line;
}

} // namespace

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

TEST_CASE("A line that comes in parts stays whole") {
    LineBuffer buffer;
    CHECK_FALSE(add(buffer, "world.get"));
    CHECK_FALSE(add(buffer, "Block(0,"));
    CHECK(add(buffer, "0,0)\n") == "world.getBlock(0,0,0)");
    CHECK(add(buffer, "player.getPos()\n") == "player.getPos()");
}

TEST_CASE("A line that is too long is dropped") {
    LineBuffer buffer;
    CHECK_FALSE(add(buffer, std::string(LineBuffer::MaxLength, 'a')));
    CHECK(add(buffer, "player.getPos()\n") == "player.getPos()");
}
