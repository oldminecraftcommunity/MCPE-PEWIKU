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
	font.setWidth(169, 7);
	CHECK(font.glyph(169, false).cell == 26);
	CHECK(font.width("A\xc2\xa9") == 13);
	CHECK(font.width("\xff") == 7);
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
