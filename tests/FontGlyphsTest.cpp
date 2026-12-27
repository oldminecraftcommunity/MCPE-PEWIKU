#include <doctest/doctest.h>
#include "client/gui/FontGlyphs.h"

TEST_CASE("UTF-8 font decoding handles old copyright and incomplete input") {
    const std::string text = "\xff\xc2\xa9\xd0\xaf\xe3\x81\x82\xf0\x9f\x98\x80\xe2";
    size_t pos = 0;
    CHECK(FontGlyphs::next(text, pos) == 0xa9);
    CHECK(FontGlyphs::next(text, pos) == 0xa9);
    CHECK(FontGlyphs::next(text, pos) == 0x42f);
    CHECK(FontGlyphs::next(text, pos) == 0x3042);
    CHECK(FontGlyphs::next(text, pos) == 0xfffd);
    CHECK(FontGlyphs::next(text, pos) == 0xfffd);
    CHECK(pos == text.size());
}

TEST_CASE("0.11.1 switches the whole string to Unicode and keeps distinct pen rounding") {
    FontGlyphs font;
    std::vector<unsigned char> sizes(65536);
    sizes['A'] = 0x16;
    sizes[0x420] = 0x15;
    sizes[0x3042] = 0x0f;
    font.loadUnicode(sizes.data());
    font.setWidth('A', 6);
    font.setWidth(26, 8);
    CHECK(font.glyph(169, false).cell == 26);
    CHECK(font.width("A\xc2\xa9") == 14);
    CHECK(font.width("\xff") == 8);
    CHECK(font.width("A\nAA") == 12);
    CHECK(font.width("A\xc2\xa7lA\xc2\xa7rA") == 19);
    const std::string text = "A\xd0\xa0\xe3\x81\x82";
    CHECK(font.wide(text));
    CHECK(font.width(text) == 4 + 3 + 9);
    std::vector<int> pages, positions;
    font.layout(text, true, [&](FontGlyphs::Glyph g, FontGlyphs::Style, int x, int) {
        pages.push_back(g.page);
        positions.push_back(x);
    });
    REQUIRE(pages.size() == 3);
    CHECK(pages[0] == 0);
    CHECK(pages[1] == 4);
    CHECK(pages[2] == 0x30);
    CHECK(positions[1] == 4);
    CHECK(positions[2] == 8);
}

namespace {
// Every letter of default8.png is 6 wide, only U+041B is 8; an empty cell is 1 wide
FontGlyphs makeFont(bool hasCyrillic) {
    FontGlyphs font;
    std::vector<unsigned char> sizes(65536, 0x07);
    font.loadUnicode(sizes.data());
    for (int i = 0; i < FontGlyphs::CELLS; ++i)
        font.setWidth(i, i < 256 || hasCyrillic ? 6 : 1);
    if (hasCyrillic) font.setWidth(256 + 0x1b, 8);
    return font;
}
} // namespace

TEST_CASE("Cyrillic comes from default8.png when the texture has it") {
    const std::string text = "A\xd0\x9b"; // U+041B
    const FontGlyphs font = makeFont(true);
    CHECK_FALSE(font.wide(text));
    CHECK(font.width(text) == 6 + 8);
    std::vector<int> cells;
    const int drawn = font.layout(text, true, [&](FontGlyphs::Glyph g, FontGlyphs::Style, int, int) {
        CHECK(g.page == -1);
        cells.push_back(g.cell);
    });
    CHECK(drawn == font.width(text));
    CHECK(cells == std::vector<int>{'A', 256 + 0x1b});

    CHECK(makeFont(false).wide(text));
    CHECK_FALSE(font.wide("a\xc2\xa0z")); // a no-break space
    CHECK(font.width("a\xc2\xa0z") == 16);
}

TEST_CASE("A text is as wide as it is drawn") {
    FontGlyphs font = makeFont(true);
    const auto isMeasuredAsDrawn = [&font](const std::string& text) {
        return font.width(text) == font.layout(text, true, [](FontGlyphs::Glyph, FontGlyphs::Style, int, int) {});
    };
    // The cells of these letters are not in the order of their codes
    int width = 2;
    for (int cell = 0; cell < 256; ++cell)
        if (cell < 32 || cell >= 128) font.setWidth(cell, width = width % 7 + 1);
    CHECK_FALSE(font.wide("Español é ü í ğ ş ı œ"));
    CHECK(isMeasuredAsDrawn("Español"));
    CHECK(isMeasuredAsDrawn("é ü í"));
    CHECK(isMeasuredAsDrawn("ğ ş ı œ"));
    CHECK(isMeasuredAsDrawn("\xc2\xa7lÜber"));
}

TEST_CASE("Text wraps between words and breaks only words wider than a line") {
    const FontGlyphs font = makeFont(true);
    using Lines = std::vector<std::string>;
    CHECK(font.wrap("", 100).empty());
    CHECK(font.wrap("Мир  на двоих", 6 * 5 + 4) == Lines{"Мир на", "двоих"});
    CHECK(font.wrap("Мир на двоих", 6 * 5 + 3) == Lines{"Мир", "на", "двоих"});
    CHECK(font.wrap("Я строю мегаструктуру", 6 * 6) == Lines{"Я", "строю", "мегаст", "руктур", "у"});
    CHECK(font.wrap("新しい世界", 5 * 2) == Lines{"新し", "い世", "界"});
    CHECK(font.wrap("Мы", 1) == Lines{"М", "ы"});
}

TEST_CASE("The last of too many lines ends with dots instead of its last words") {
    FontGlyphs font;
    for (int cell = 0; cell < FontGlyphs::CELLS; ++cell)
        font.setWidth(cell, 6);
    using Lines = std::vector<std::string>;
    CHECK(font.wrap("Мы строим дом", 6 * 6, 3) == Lines{"Мы", "строим", "дом"});
    CHECK(font.wrap("Мы и вы строим дом", 6 * 7 + 4, 1) == Lines{"Мы и..."});
    CHECK(font.wrap("Мы строим дом", 6 * 6, 2) == Lines{"Мы", "стр..."});
    CHECK(font.wrap("Мы строим дом", 6 * 6, 0).empty());
}

TEST_CASE("Text wider than the place is cut by whole characters") {
    const FontGlyphs font = makeFont(true);
    CHECK(font.cut("Булыжник", 48) == "Булыжник");
    CHECK(font.cut("Булыжник", 47) == "Булы...");
    CHECK(font.cut("Булыжник", 5) == "...");
}
