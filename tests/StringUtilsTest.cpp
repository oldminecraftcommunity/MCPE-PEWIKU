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
