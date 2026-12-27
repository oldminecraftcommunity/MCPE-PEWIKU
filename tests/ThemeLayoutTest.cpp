#include <doctest/doctest.h>

#include "client/gui/GuiScale.h"
#include "client/gui/components/CategoryColumnLayout.h"
#include "client/gui/components/ChoiceLayout.h"
#include "client/gui/components/PageLayout.h"
#include "client/gui/components/ProgressBarLayout.h"
#include "client/gui/components/QuestionWindowLayout.h"
#include "client/gui/components/ScrollListLayout.h"
#include "client/gui/components/rows/SliderRowLayout.h"

#include <string>
#include <vector>

// The places of the mock-ups are for a window of 320x180
namespace {

std::string name(const IntRectangle& r) {
    return std::to_string(r.x) + "," + std::to_string(r.y) + " " + std::to_string(r.w) + "x" + std::to_string(r.h);
}

bool holds(const IntRectangle& outer, const IntRectangle& inner) {
    return inner.w > 0 && inner.h > 0 && inner.x >= outer.x && inner.y >= outer.y && inner.right() <= outer.right() &&
           inner.bottom() <= outer.bottom();
}

// Each part lies inside the area and none covers another one
void checkParts(const IntRectangle& area, const std::vector<IntRectangle>& parts) {
    for (std::size_t i = 0; i < parts.size(); ++i) {
        if (!holds(area, parts[i])) FAIL("part " << i << " " << name(parts[i]) << " is outside " << name(area));
        for (std::size_t j = 0; j < i; ++j) {
            const IntRectangle &a = parts[i], &b = parts[j];
            if (a.x < b.right() && b.x < a.right() && a.y < b.bottom() && b.y < a.bottom())
                FAIL("parts " << j << " and " << i << " overlap in " << name(area));
        }
    }
}

// All sizes of the interface that GuiScale can choose
template <class Check> void forEachSize(const Check& check) {
    for (int width = GuiScale::MinWidth; width <= 960; width += 7)
        for (int height = GuiScale::MinHeight; height <= 540; height += 5)
            check(width, height);
}

} // namespace

TEST_CASE("A page puts its rows where the mock-ups have them") {
    const auto settings = PageLayout::calculate(320, 180, true, PageLayout::BesideColumn);
    CHECK(name(settings.header) == "0,0 320x27");
    CHECK(name(settings.column) == "0,27 38x153");
    CHECK(name(settings.list) == "39,27 281x153");
    CHECK(settings.rowsX == 44);
    CHECK(settings.rowsX + settings.rowsWidth == 309);

    const auto form = PageLayout::calculate(320, 180, false, PageLayout::Form);
    CHECK(name(form.list) == "0,27 320x153");
    CHECK(form.rowsX == 10);
    CHECK(form.rowsWidth == 300);

    const auto worlds = PageLayout::calculate(320, 180, false, PageLayout::Worlds);
    CHECK(worlds.rowsX == 8);
    CHECK(worlds.rowsWidth == 304);

    // In a wide window the column does not grow and stands in the middle of its space
    const auto wide = PageLayout::calculate(801, 400, true, PageLayout::BesideColumn);
    CHECK(wide.rowsWidth == 340);
    CHECK(wide.rowsX - 44 == 790 - wide.rowsX - wide.rowsWidth);
}

TEST_CASE("The categories fit into every window") {
    const auto layout = CategoryColumnLayout::calculate(IntRectangle(0, 27, 38, 153), 5);
    CHECK(name(layout.cell(0)) == "8,30 22x22");
    CHECK(name(layout.cell(4)) == "8,154 22x22");
    CHECK(name(layout.tab(0)) == "4,27 35x28");
    CHECK(name(layout.button(1)) == "0,58 38x31");

    for (int height = GuiScale::MinHeight; height <= 540; ++height) {
        const IntRectangle area(0, 27, 38, height - 27);
        const auto column = CategoryColumnLayout::calculate(area, 5);
        std::vector<IntRectangle> cells;
        for (int i = 0; i < 5; ++i)
            cells.push_back(column.cell(i));
        checkParts(area, cells);
        CHECK(column.tab(4).bottom() <= height);
    }
}

TEST_CASE("One of several shares the strip equally until a text needs more") {
    const auto equal = ChoiceLayout::split(52, 249, {40, 40, 40});
    CHECK(equal[1].x == 52 + 83);
    CHECK(equal[2].width == 83);
    CHECK(ChoiceLayout::split(52, 249, {60, 50})[0].width == 124);

    // «Убить», «Выгнать» and «Забанить» of the card of a player
    const auto buttons = ChoiceLayout::split(148, 153, {30, 43, 48}, 4);
    CHECK(buttons[0].width == 38);
    CHECK(buttons[1].x == 148 + 38 + 4);
    CHECK(buttons[2].x + buttons[2].width == 148 + 153);

    for (int width = 60; width < 400; width += 7) {
        for (int longest = 5; longest < 80; longest += 5) {
            const std::vector<int> texts = {10, longest, 14};
            const auto parts = ChoiceLayout::split(3, width, texts);
            int x = 3;
            for (std::size_t i = 0; i < parts.size(); ++i) {
                CHECK(parts[i].x == x);
                if (10 + 14 + longest <= width) CHECK(parts[i].width >= texts[i]);
                x += parts[i].width;
            }
            CHECK(x == 3 + width);
        }
    }
}

TEST_CASE("The sizes of a world stand in two lines") {
    // Three sizes, then one more and the infinite world, which takes two places
    const auto sizes = ChoiceLayout::place(10, 50, 300, 22, 3, {1, 1, 1, 1, 2});
    CHECK(name(sizes.parts[2]) == "210,50 100x22");
    CHECK(name(sizes.parts[3]) == "10,72 100x22");
    CHECK(name(sizes.parts[4]) == "110,72 200x22");
    CHECK(name(sizes.whole) == "10,50 300x44");

    // The only generator does not take the whole line
    CHECK(name(ChoiceLayout::place(10, 50, 300, 22, 3, {1}).whole) == "10,50 100x22");
}

TEST_CASE("The thumb of a slider comes under the pointer") {
    using namespace SliderRowLayout;
    CHECK(thumb(249, 0) == 0);
    CHECK(thumb(249, 0.5f) == 121);
    CHECK(thumb(249, 1) + ThumbWidth == 249);
    for (int pointer = 40; pointer <= 320; ++pointer) {
        const float share = shareAt(52, 249, pointer);
        CHECK(share >= 0);
        CHECK(share <= 1);
        const int middle = 52 + thumb(249, share) + ThumbWidth / 2;
        if (pointer >= 52 + ThumbWidth / 2 && pointer <= 301 - ThumbWidth / 2 - 1) CHECK(middle == pointer);
    }
    for (int steps = 2; steps <= 5; ++steps)
        for (int step = 0; step < steps; ++step) {
            CHECK(nearestStep(shareOf(step, steps), steps) == step);
            const int x = mark(249, step, steps);
            CHECK(x >= 0);
            CHECK(x + MarkWidth <= 249);
            CHECK_FALSE(showsMark(x, thumb(249, shareOf(step, steps))));
        }
}

TEST_CASE("A question has the size of the mock-ups") {
    using namespace QuestionWindowLayout;
    const auto remove = calculate(320, 180, Width, {1, false, false});
    CHECK(remove.window.h == 75);
    CHECK(remove.titleY - remove.window.y == 11);
    CHECK(remove.linesY - remove.window.y == 28);
    CHECK(remove.window.bottom() - remove.buttons.bottom() == 8);
    CHECK(calculate(320, 180, Width, {2, false, false}).window.h == 86);

    const auto password = calculate(320, 180, WidthWithField, {1, true, false});
    CHECK(name(password.window) == "38,38 244x104");
    CHECK(name(password.field) == "46,80 228x22");
    CHECK(name(password.buttons) == "46,110 228x24");

    // The keyboard of a phone leaves the upper half
    const auto phone = calculate(320, 90, WidthWithField, {1, true, false});
    CHECK(name(phone.window) == "38,2 244x85");
    CHECK(phone.hasTitle);
    CHECK(phone.hasLines);
    CHECK(phone.buttons.h == 22);
}

TEST_CASE("A question stays above the keyboard and shows a mistake") {
    using namespace QuestionWindowLayout;
    forEachSize([](int width, int height) {
        for (int lines = 1; lines <= 3; ++lines) {
            const int wide = widest(width, WidthWithField);
            const IntRectangle visible(0, 0, width, height / 2);
            const auto question = calculate(width, visible.h, wide, {lines, true, false});
            checkParts(visible, {question.window});
            checkParts(question.window, {question.field, question.buttons});
            CHECK(question.hasTitle);
            CHECK(calculate(width, visible.h, wide, {1, true, true}).hasLines);
        }
    });
}

TEST_CASE("The row that is typed into fits above the keyboard of a phone") {
    // A caption, a field and the space under them
    constexpr int RowHeight = 11 + 22 + 7;
    for (int height = GuiScale::MinHeight; height <= 540; ++height) {
        const int top = PageLayout::HeaderHeight, space = height / 2 - top;
        for (int rowY = -200; rowY <= 400; rowY += 7) {
            const int shown = rowY + ScrollListLayout::reveal(top, space, rowY, RowHeight);
            CHECK(shown >= top);
            CHECK(shown + RowHeight <= height / 2);
        }
    }
}

TEST_CASE("The steps of the entry share the bar with their own gap") {
    const IntRectangle bar(30, 80, 260, 10);
    int x = bar.x;
    for (int i = 0; i < 4; ++i) {
        const auto step = ProgressBarLayout::step(bar, 4, i, 3);
        CHECK(step.x == x);
        x = step.right() + 3;
    }
    CHECK(x - 3 == bar.right());
}
