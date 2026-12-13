#include <doctest/doctest.h>

#include "util/StringUtils.h"

TEST_CASE("UTF-8 text is counted and erased by characters") {
    std::string text = "a\xd0\x9c\xe2\x82\xac\xf0\x9f\x98\x80"; // 1, 2, 3 and 4 bytes
    CHECK(Util::utf8Length(text) == 4);
    Util::utf8RemoveLast(text);
    CHECK(text == "a\xd0\x9c\xe2\x82\xac");
    Util::utf8RemoveLast(text);
    CHECK(text == "a\xd0\x9c");
    Util::utf8RemoveLast(text);
    Util::utf8RemoveLast(text);
    CHECK(text.empty());
    Util::utf8RemoveLast(text);
    CHECK(Util::utf8Length(text) == 0);
}

TEST_CASE("UTF-8 text is cut between characters") {
    const std::string text = "a\xd0\x9c\xe2\x82\xac\xf0\x9f\x98\x80";
    CHECK(Util::utf8Cut(text, 0) == "");
    CHECK(Util::utf8Cut(text, 2) == "a\xd0\x9c");
    CHECK(Util::utf8Cut(text, 3) == "a\xd0\x9c\xe2\x82\xac");
    CHECK(Util::utf8Cut(text, 4) == text);
    CHECK(Util::utf8Cut(text, 100) == text);
}

TEST_CASE("broken UTF-8 is read as replacement characters") {
    const std::string text = "\xd0\x9c\xd0" "a\xe2\x82"; // the last character is cut
    size_t pos = 0;
    CHECK(Util::utf8Next(text, pos) == 0x41c);
    CHECK(Util::utf8Next(text, pos) == 0xfffd);
    CHECK(Util::utf8Next(text, pos) == 'a');
    CHECK(Util::utf8Next(text, pos) == 0xfffd);
    CHECK(Util::utf8Next(text, pos) == 0xfffd);
    CHECK(pos == text.size());
}

TEST_CASE("toLower changes only Latin letters") {
    CHECK(Util::toLower("CON-9 \xd0\x9c") == "con-9 \xd0\x9c");
}

TEST_CASE("format accepts the placeholders of both games") {
    CHECK(Util::format("%1 days ago", {"3"}) == "3 days ago");
    CHECK(Util::format("%2$s, %1$s", {"a", "b"}) == "b, a");
    CHECK(Util::format("%s and %d", {"a", "7"}) == "a and 7");
    CHECK(Util::format("%1%%", {"50"}) == "50%");
    CHECK(Util::format("%1", {"%1 %s"}) == "%1 %s");
    CHECK(Util::format("%s %s %2 100% %x", {"a"}) == "a %s %2 100% %x");
}
