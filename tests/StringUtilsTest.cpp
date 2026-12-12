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
