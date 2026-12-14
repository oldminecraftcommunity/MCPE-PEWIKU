#include <doctest/doctest.h>
#include "client/gui/screens/options/LanguageScreenLayout.h"
#include "client/gui/components/ScrollListLayout.h"

TEST_CASE("LanguageScreen matches the 1280x720 reference at GUI scale four") {
	const auto list = LanguageScreenLayout::calculate(320, 180, 18, 144);
	CHECK(list.x == 83);
	CHECK(list.y == 26);
	CHECK(list.width == 154);
	CHECK(list.height == 154);
	CHECK(LanguageScreenLayout::calculate(321, 180, 18, 144).x == 83);
}

TEST_CASE("LanguageScreen distinguishes a tap from vertical scrolling on release") {
	using LanguageScreenLayout::isTap;
	CHECK(isTap(51, 49));
	CHECK(isTap(51, 51));
	CHECK(isTap(51, 53));
	CHECK_FALSE(isTap(51, 48));
	CHECK_FALSE(isTap(51, 54));
}

TEST_CASE("LanguageScreen direction changes wrap and reveal the selection") {
	using LanguageScreenLayout::adjacent;
	CHECK(adjacent(13, 14, true) == 0);
	CHECK(adjacent(0, 14, false) == 13);
	CHECK(adjacent(1, 14, true) == 2);
	CHECK(adjacent(1, 14, false) == 0);
	CHECK(adjacent(0, 1, true) == 0);
	CHECK(adjacent(-1, 0, true) == -1);
	using ScrollListLayout::reveal;
	CHECK(reveal(26, 154, 52, 26) == 0);
	CHECK(reveal(26, 154, 30, 26) == 1);
	CHECK(reveal(26, 154, 149, 26) == 0);
	CHECK(reveal(26, 154, 150, 26) == -1);
	CHECK(reveal(26, 154, 260, 26) == -111);
}
